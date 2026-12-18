// eventrepository.h
// Слой хранения SQLite: открытие БД, создание схемы, CRUD событий.
// Единственное место, где приложение напрямую работает с QSqlDatabase.
#pragma once
#include <QSqlDatabase>
#include <QVector>
#include "core/event.h"

class EventRepository {
public:
    explicit EventRepository(const QString& dbPath = QString());
    ~EventRepository();

    bool open();
    void close();

    QVector<Event> loadAll() const;
    bool insert(Event& e);
    bool update(const Event& e);
    bool remove(int id);

private:
    bool createSchema();
    QSqlDatabase m_db;
    QString m_dbPath;
};