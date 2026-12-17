#include "core/logger.h"
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QStandardPaths>
#include <QDir>

static QString s_logFilePath;

void Logger::init() {
    // Определяем папку для логов (AppDataLocation)
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    s_logFilePath = dir + "/log.txt";

    // Очищаем старый лог при запуске (или можно оставлять историю)
    QFile file(s_logFilePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QTextStream out(&file);
        out << "=== Лог запущен: " << QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm:ss") << " ===\n";
        file.close();
    }
}

void Logger::log(const QString& message) {
    QFile file(s_logFilePath);
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&file);
        out << "[" << QDateTime::currentDateTime().toString("HH:mm:ss") << "] INFO: " << message << "\n";
        file.close();
    }
}

void Logger::error(const QString& message) {
    QFile file(s_logFilePath);
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&file);
        out << "[" << QDateTime::currentDateTime().toString("HH:mm:ss") << "] ERROR: " << message << "\n";
        file.close();
    }
}