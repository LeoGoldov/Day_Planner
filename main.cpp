#include <QApplication>
#include "windows/mainwindow.h"
#include "core/logger.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("DayPlanner");
    QCoreApplication::setApplicationName("DayPlanner");

    Logger::init(); // <--- Инициализируем логгер
    Logger::log("Приложение запущено");

    MainWindow w;
    w.show();
    return app.exec();
}