// mainwindow.h
// Главное окно приложения: календарь, список, шкала суток, тулбар, меню.
// Координирует CRUD, темы, настройки, импорт, погоду, новости и логирование.
#pragma once
#include <QMainWindow>

class EventModel;
class EventRepository;
class QListView;
class DayTimelineWidget;
class QSplitter;
class QCalendarWidget;
class EventImporter;
class QThread;
class QProgressBar;
class QComboBox;
class WeatherClient;
class CityResolver;
class QLineEdit;
class QLabel;
class NewsClient;
class QComboBox;
class QLineEdit;
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

signals:
    void startImportRequest(const QString& path);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onAdd();
    void onEdit();
    void onRemove();
    void toggleTheme();
    void onImportJson();
    void onNews();
    void onExportJson();

private:
    void setupUi();
    void updateWeather();
    void updateCalendarHighlights(); // <--- ДОБАВИТЬ ВОТ ЭТУ СТРОКУ
    void updateCategoryFilter();
    QLabel* m_weatherLabel = nullptr;

    EventRepository* m_repo = nullptr;
    EventModel* m_model = nullptr;
    QListView* m_view = nullptr;
    DayTimelineWidget* m_timeline = nullptr;
    QSplitter* m_splitter = nullptr;
    QCalendarWidget* m_calendar = nullptr;
    bool m_darkTheme = false;

    QThread* m_importThread = nullptr;
    EventImporter* m_importer = nullptr;
    QProgressBar* m_progressBar = nullptr;

    QComboBox* m_cityCombo = nullptr;
    WeatherClient* m_weather = nullptr;
    CityResolver* m_cityResolver = nullptr;
    QLineEdit* m_citySearchEdit = nullptr;
    NewsClient* m_news = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QComboBox* m_categoryFilter = nullptr;
};