// eventmodel.h
// Модель списка событий (QAbstractListModel) для QListView и DayTimelineWidget.
// Фильтрует события по дате, тексту и категории; синхронизирует CRUD с БД.
#pragma once
#include <QAbstractListModel>
#include <QVector>
#include <QDate>
#include <QString>
#include "core/event.h"

class EventRepository;

class EventModel : public QAbstractListModel {
    Q_OBJECT
public:
    explicit EventModel(EventRepository* repo, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;

    void reload();
    bool addEvent(Event& e);
    bool updateEvent(int row, const Event& e);
    bool removeEvent(int row);
    Event eventAt(int row) const;

    void setFilterDate(const QDate& date);
    void setFilterText(const QString& text);
    void setFilterCategory(const QString& category);

    QList<QDate> getDatesWithEvents() const;

private:
    EventRepository* m_repo = nullptr;
    QVector<Event> m_events;
    QDate m_filterDate;
    QString m_filterText;
    QString m_filterCategory;
};