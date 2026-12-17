#include "windows/mainwindow.h"
#include "windows/eventdialog.h"
#include "models/eventmodel.h"
#include "core/eventrepository.h"
#include "core/eventimporter.h"
#include "core/weatherclient.h"
#include "core/cityresolver.h"
#include "core/newsclient.h"
#include "core/logger.h"
#include "widgets/daytimelinewidget.h"
#include "windows/newsdialog.h"

#include <QStatusBar>
#include <QListView>
#include <QToolBar>
#include <QMessageBox>
#include <QShortcut>
#include <QSplitter>
#include <QCalendarWidget>
#include <QSettings>
#include <QCloseEvent>
#include <QApplication>
#include <QFile>
#include <QThread>
#include <QProgressBar>
#include <QFileDialog>
#include <QComboBox>
#include <QLineEdit>
#include <QLabel>
#include <QDebug>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    Logger::log("Создание главного окна");

    m_repo = new EventRepository();
    if (!m_repo->open()) {
        QMessageBox::critical(this, "Ошибка", "Не удалось открыть базу данных. Подробности в log.txt.");
        Logger::error("КРИТИЧЕСКАЯ ОШИБКА: Не удалось открыть БД!");
    }

    m_model = new EventModel(m_repo, this);
    m_model->reload();

    setupUi();

    // === ФОНОВЫЙ ИМПОРТ ===
    m_importThread = new QThread(this);
    m_importer = new EventImporter(m_repo);
    m_importer->moveToThread(m_importThread);

    connect(m_importThread, &QThread::finished, m_importer, &QObject::deleteLater);
    connect(this, &MainWindow::startImportRequest, m_importer, &EventImporter::importFile);
    connect(m_importer, &EventImporter::progressChanged, this, [this](int p) {
        m_progressBar->setValue(p);
        });
    connect(m_importer, &EventImporter::finished, this, [this](int added) {
        m_progressBar->setVisible(false);
        statusBar()->showMessage(QString("Импортировано: %1").arg(added), 3000);
        m_model->reload();
        updateCalendarHighlights();
        });
    connect(m_importer, &EventImporter::errorOccurred, this, [this](const QString& err) {
        m_progressBar->setVisible(false);
        QMessageBox::warning(this, "Ошибка импорта", err);
        Logger::error("Ошибка импорта: " + err);
        });
    m_importThread->start();

    // === ПОГОДА ===
    m_weather = new WeatherClient(this);
    connect(m_weather, &WeatherClient::weatherReady, this, [this](const QString& info) {
        if (m_weatherLabel) m_weatherLabel->setText(info);
        });
    connect(m_weather, &WeatherClient::errorOccurred, this, [this](const QString& err) {
        qDebug() << "[WEATHER]" << err;
        if (m_weatherLabel) m_weatherLabel->setText("Погода: —");
        });

    // === ГЕОКОДЕР ===
    m_cityResolver = new CityResolver(this);
    connect(m_cityResolver, &CityResolver::resolved, this, [this](double lat, double lon, const QString& name) {
        m_weather->fetchWeather(m_calendar->selectedDate(), lat, lon);
        statusBar()->showMessage("Город: " + name, 3000);
        });
    connect(m_cityResolver, &CityResolver::errorOccurred, this, [this](const QString& err) {
        statusBar()->showMessage("Ошибка: " + err, 3000);
        });

    // === НОВОСТИ ===
    m_news = new NewsClient(this);
    connect(m_news, &NewsClient::newsReady, this,
        [this](const QList<QPair<QString, QString>>& items) {
            NewsDialog dlg(items, this);
            dlg.exec();
        });
    connect(m_news, &NewsClient::errorOccurred, this, [this](const QString& err) {
        QMessageBox::warning(this, "Новости", err);
        });

    // Восстанавливаем размер окна
    QSettings settings("DayPlanner", "App");
    restoreGeometry(settings.value("geometry").toByteArray());

    updateWeather();
}

MainWindow::~MainWindow() {
    Logger::log("Приложение закрывается");
    if (m_importThread) {
        m_importThread->quit();
        m_importThread->wait();
    }
    m_repo->close();
    delete m_repo;
}

void MainWindow::setupUi() {
    m_calendar = new QCalendarWidget(this);
    m_calendar->setGridVisible(true);

    m_view = new QListView(this);
    m_view->setModel(m_model);

    m_timeline = new DayTimelineWidget(m_model, this);
    m_timeline->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    m_splitter = new QSplitter(Qt::Horizontal, this);
    m_splitter->addWidget(m_calendar);
    m_splitter->addWidget(m_view);
    m_splitter->addWidget(m_timeline);

    m_splitter->setStretchFactor(0, 1);
    m_splitter->setStretchFactor(1, 1);
    m_splitter->setStretchFactor(2, 2);
    setCentralWidget(m_splitter);

    // Календарь
    connect(m_calendar, &QCalendarWidget::selectionChanged, this, [this]() {
        m_model->setFilterDate(m_calendar->selectedDate());
        updateWeather();
        });
    connect(m_calendar, &QCalendarWidget::currentPageChanged, this, [this](int, int) {
        updateCalendarHighlights();
        });

    // Тулбар
    auto* tb = addToolBar("Главная");

    m_citySearchEdit = new QLineEdit(this);
    m_citySearchEdit->setPlaceholderText("Город...");
    m_citySearchEdit->setMaximumWidth(140);
    tb->addWidget(m_citySearchEdit);

    m_weatherLabel = new QLabel("Погода...", this);
    m_weatherLabel->setMinimumWidth(260);
    tb->addWidget(m_weatherLabel);

    tb->addSeparator();

    tb->addAction("Добавить", this, &MainWindow::onAdd);
    tb->addAction("Редактировать", this, &MainWindow::onEdit);
    tb->addAction("Удалить", this, &MainWindow::onRemove);
    tb->addSeparator();
    tb->addAction("Сменить тему", this, &MainWindow::toggleTheme);
    tb->addAction("Импорт из JSON", this, &MainWindow::onImportJson);
    tb->addAction("Новости", this, &MainWindow::onNews);

    connect(m_citySearchEdit, &QLineEdit::returnPressed, this, [this]() {
        QString text = m_citySearchEdit->text().trimmed();
        if (!text.isEmpty()) {
            m_cityResolver->resolve(text);
        }
        });

    connect(m_timeline, &DayTimelineWidget::eventClicked, this, [this](int row) {
        m_view->setCurrentIndex(m_model->index(row));
        });

    new QShortcut(QKeySequence::New, this, SLOT(onAdd()));
    new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_D), this, SLOT(onRemove()));

    statusBar()->showMessage("Готово");

    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setMaximumWidth(200);
    m_progressBar->setVisible(false);
    statusBar()->addPermanentWidget(m_progressBar);

    resize(1000, 600);
    setWindowTitle("Планировщик дня");

    updateCalendarHighlights();
    toggleTheme(); // применяем тему при старте
}

void MainWindow::updateWeather() {
    if (!m_calendar || !m_weather) return;
    // По умолчанию — Москва (55.75, 37.61).
    // При вводе города через поле ввода геокодер сам вызовет fetchWeather.
    QDate date = m_calendar->selectedDate();
    m_weather->fetchWeather(date, 55.75, 37.61);
}

void MainWindow::updateCalendarHighlights() {
    m_calendar->setDateTextFormat(QDate(), QTextCharFormat());

    QList<QDate> dates = m_model->getDatesWithEvents();

    QTextCharFormat format;
    format.setFontWeight(QFont::Bold);
    format.setForeground(QBrush(QColor(41, 128, 185)));
    if (m_darkTheme) {
        format.setBackground(QBrush(QColor(14, 99, 156)));
    }
    else {
        format.setBackground(QBrush(QColor(232, 244, 252)));
    }

    for (const QDate& date : dates) {
        m_calendar->setDateTextFormat(date, format);
    }
}

void MainWindow::onAdd() {
    EventDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        Event e = dlg.event();
        if (e.date.isNull()) {
            e.date = m_calendar->selectedDate();
        }
        Logger::log("Добавлено событие: " + e.description);
        m_model->addEvent(e);
        updateCalendarHighlights();
    }
}

void MainWindow::onEdit() {
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) return;
    EventDialog dlg(m_model->eventAt(idx.row()), this);
    if (dlg.exec() == QDialog::Accepted) {
        Event e = dlg.event();
        e.id = m_model->eventAt(idx.row()).id;
        m_model->updateEvent(idx.row(), e);
        updateCalendarHighlights();
    }
}

void MainWindow::onRemove() {
    const QModelIndex idx = m_view->currentIndex();
    if (!idx.isValid()) return;
    if (QMessageBox::question(this, "Удаление", "Удалить событие?") == QMessageBox::Yes) {
        Logger::log("Удалено событие из строки: " + QString::number(idx.row()));
        m_model->removeEvent(idx.row());
        updateCalendarHighlights();
    }
}

void MainWindow::onImportJson() {
    QString path = QFileDialog::getOpenFileName(this, "Импорт JSON", "", "JSON (*.json)");
    if (path.isEmpty()) return;

    Logger::log("Запущен импорт JSON: " + path);
    m_progressBar->setValue(0);
    m_progressBar->setVisible(true);
    statusBar()->showMessage("Импорт...");

    emit startImportRequest(path);
}

void MainWindow::onNews() {
    statusBar()->showMessage("Загрузка новостей...", 2000);
    m_news->fetchNews();
}

void MainWindow::toggleTheme() {
    m_darkTheme = !m_darkTheme;

    QFile file(m_darkTheme ? ":/themes/dark.qss" : ":/themes/light.qss");
    if (file.open(QFile::ReadOnly | QFile::Text)) {
        qApp->setStyleSheet(QString::fromUtf8(file.readAll()));
        file.close();
    }
    updateCalendarHighlights();
    if (m_timeline) m_timeline->setDarkTheme(m_darkTheme);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    QSettings settings("DayPlanner", "App");
    settings.setValue("geometry", saveGeometry());
    QMainWindow::closeEvent(event);
}