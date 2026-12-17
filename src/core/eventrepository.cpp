#include "core/eventrepository.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>

EventRepository::EventRepository(const QString& dbPath) {
    if (dbPath.isEmpty()) {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dir);
        m_dbPath = dir + "/dayplanner.db";
    }
    else {
        m_dbPath = dbPath;
    }
    m_db = QSqlDatabase::addDatabase("QSQLITE", "dayplanner");
    m_db.setDatabaseName(m_dbPath);
}

EventRepository::~EventRepository() {
    close();
    QSqlDatabase::removeDatabase("dayplanner");
}

bool EventRepository::open() {
    if (!m_db.open()) return false;
    return createSchema();
}

void EventRepository::close() {
    if (m_db.isOpen()) m_db.close();
}

bool EventRepository::createSchema() {
    QSqlQuery q(m_db);
    return q.exec("CREATE TABLE IF NOT EXISTS events ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " date TEXT NOT NULL, time TEXT NOT NULL,"
        " description TEXT NOT NULL, category TEXT)");
}

QVector<Event> EventRepository::loadAll() const {
    QVector<Event> result;
    QSqlQuery q(m_db);
    if (q.exec("SELECT id, date, time, description, category FROM events ORDER BY date, time")) {
        while (q.next()) {
            Event e;
            e.id = q.value(0).toInt();
            e.date = QDate::fromString(q.value(1).toString(), Qt::ISODate);
            e.time = QTime::fromString(q.value(2).toString(), "HH:mm");
            e.description = q.value(3).toString();
            e.category = q.value(4).toString();
            result.append(e);
        }
    }
    return result;
}

bool EventRepository::insert(Event& e) {
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO events(date, time, description, category) VALUES(?,?,?,?)");
    q.addBindValue(e.date.toString(Qt::ISODate));
    q.addBindValue(e.time.toString("HH:mm"));
    q.addBindValue(e.description);
    q.addBindValue(e.category);
    if (!q.exec()) return false;
    e.id = q.lastInsertId().toInt();
    return true;
}

bool EventRepository::update(const Event& e) {
    QSqlQuery q(m_db);
    q.prepare("UPDATE events SET date=?, time=?, description=?, category=? WHERE id=?");
    q.addBindValue(e.date.toString(Qt::ISODate));
    q.addBindValue(e.time.toString("HH:mm"));
    q.addBindValue(e.description);
    q.addBindValue(e.category);
    q.addBindValue(e.id);
    return q.exec();
}

bool EventRepository::remove(int id) {
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM events WHERE id=?");
    q.addBindValue(id);
    return q.exec();
}