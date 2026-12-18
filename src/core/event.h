// event.h
// Структура события предметной области: дата, время, описание, категория.
// Содержит валидацию isValid(), отделена от UI и хранилища.
#pragma once
#include <QString>
#include <QDate>
#include <QTime>

struct Event {
    int     id = -1;
    QDate   date;
    QTime   time;
    QString description;
    QString category;

    bool isValid() const {
        return !description.trimmed().isEmpty() && date.isValid() && time.isValid();
    }
};