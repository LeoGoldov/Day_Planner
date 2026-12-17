#pragma once
#include <QString>

class Logger {
public:
    // Инициализация (задает путь к файлу)
    static void init();

    // Запись сообщения в лог
    static void log(const QString& message);

    // Запись ошибки
    static void error(const QString& message);
};