#include "windows/eventdialog.h"
#include <QDateEdit>
#include <QTimeEdit>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QInputDialog>
#include <QSettings>

EventDialog::EventDialog(QWidget* parent) : QDialog(parent) {
    setupUi();
    loadCategories();
}

EventDialog::EventDialog(const Event& e, QWidget* parent) : QDialog(parent) {
    setupUi();
    loadCategories();
    m_date->setDate(e.date);
    m_time->setTime(e.time);
    m_desc->setText(e.description);
    int idx = m_cat->findText(e.category);
    if (idx >= 0) m_cat->setCurrentIndex(idx);
}

void EventDialog::setupUi() {
    m_date = new QDateEdit(QDate::currentDate(), this);
    m_date->setCalendarPopup(true);

    m_time = new QTimeEdit(QTime::currentTime(), this);
    m_time->setDisplayFormat("HH:mm");

    m_desc = new QLineEdit(this);
    m_desc->setMinimumWidth(300);

    m_cat = new QComboBox(this);
    m_cat->setMinimumWidth(200);

    // Кнопка "+"
    m_addCatBtn = new QPushButton("+", this);
    m_addCatBtn->setFixedSize(28, 28);
    m_addCatBtn->setToolTip("Добавить категорию");
    m_addCatBtn->setStyleSheet(
        "QPushButton { background-color: #ffffff; color: #000000; font-weight: bold; font-size: 16px; "
        "border: 1px solid #888; border-radius: 4px; padding: 0; }"
        "QPushButton:hover { background-color: #e0e0e0; }"
    );
    connect(m_addCatBtn, &QPushButton::clicked, this, &EventDialog::onAddCategory);

    // Кнопка "−"
    m_removeCatBtn = new QPushButton("−", this);
    m_removeCatBtn->setFixedSize(28, 28);
    m_removeCatBtn->setToolTip("Удалить выбранную категорию");
    m_removeCatBtn->setStyleSheet(
        "QPushButton { background-color: #ffffff; color: #000000; font-weight: bold; font-size: 16px; "
        "border: 1px solid #888; border-radius: 4px; padding: 0; }"
        "QPushButton:hover { background-color: #e0e0e0; }"
    );
    connect(m_removeCatBtn, &QPushButton::clicked, this, &EventDialog::onRemoveCategory);

    auto* catLayout = new QHBoxLayout();
    catLayout->addWidget(m_cat);
    catLayout->addWidget(m_addCatBtn);
    catLayout->addWidget(m_removeCatBtn);

    auto* form = new QFormLayout;
    form->addRow("Дата:", m_date);
    form->addRow("Время:", m_time);
    form->addRow("Описание:", m_desc);
    form->addRow("Категория:", catLayout);

    auto* btn = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(btn, &QDialogButtonBox::accepted, this, [this]() {
        if (m_desc->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, "Ошибка", "Описание не может быть пустым!");
            return;
        }
        accept();
        });
    connect(btn, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* lay = new QVBoxLayout(this);
    lay->addLayout(form);
    lay->addWidget(btn);
    setWindowTitle("Событие");
}

void EventDialog::loadCategories() {
    QSettings settings("DayPlanner", "App");
    QStringList cats = settings.value("categories", QStringList{ "Работа", "Личное", "Учёба", "Спорт" }).toStringList();
    m_cat->clear();
    m_cat->addItems(cats);
}

void EventDialog::saveCategories() {
    QSettings settings("DayPlanner", "App");
    QStringList cats;
    for (int i = 0; i < m_cat->count(); ++i) {
        cats.append(m_cat->itemText(i));
    }
    settings.setValue("categories", cats);
}

void EventDialog::onAddCategory() {
    bool ok;
    QString text = QInputDialog::getText(this, "Новая категория",
        "Введите название:", QLineEdit::Normal,
        "", &ok);
    if (ok && !text.trimmed().isEmpty()) {
        if (m_cat->findText(text.trimmed()) == -1) {
            m_cat->addItem(text.trimmed());
            m_cat->setCurrentText(text.trimmed());
            saveCategories();
        }
    }
}

void EventDialog::onRemoveCategory() {
    if (m_cat->count() <= 1) {
        QMessageBox::information(this, "Удаление категории", "Нельзя удалить последнюю категорию.");
        return;
    }
    QString current = m_cat->currentText();
    if (QMessageBox::question(this, "Удаление категории",
        QString("Удалить категорию «%1»?").arg(current)) == QMessageBox::Yes) {
        m_cat->removeItem(m_cat->currentIndex());
        saveCategories();
    }
}

Event EventDialog::event() const {
    Event e;
    e.date = m_date->date();
    e.time = m_time->time();
    e.description = m_desc->text().trimmed();
    e.category = m_cat->currentText();
    return e;
}