#include "models/eventmodel.h"
#include "core/eventrepository.h"

EventModel::EventModel(EventRepository* repo, QObject* parent)
    : QAbstractListModel(parent), m_repo(repo), m_filterDate(QDate::currentDate()) {}

int EventModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : m_events.size();
}

QVariant EventModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_events.size()) return {};
    const Event& e = m_events.at(index.row());
    if (role == Qt::DisplayRole)
        return QString("%1  %2  [%3]")
        .arg(e.time.toString("HH:mm"), e.description, e.category);
    return {};
}

void EventModel::reload() {
    beginResetModel();
    m_events.clear();
    QVector<Event> all = m_repo->loadAll();
    for (const Event& e : all) {
        if (e.date != m_filterDate) continue;
        if (!m_filterCategory.isEmpty() && e.category != m_filterCategory) continue;
        if (!m_filterText.isEmpty()
            && !e.description.contains(m_filterText, Qt::CaseInsensitive)) continue;
        m_events.append(e);
    }
    endResetModel();
}

void EventModel::setFilterDate(const QDate& date) {
    m_filterDate = date;
    reload();
}

void EventModel::setFilterText(const QString& text) {
    m_filterText = text.trimmed();
    reload();
}

void EventModel::setFilterCategory(const QString& category) {
    m_filterCategory = category;
    reload();
}

bool EventModel::addEvent(Event& e) {
    if (e.date.isNull()) e.date = m_filterDate;
    if (!m_repo->insert(e)) return false;

    if (e.date == m_filterDate
        && (m_filterCategory.isEmpty() || e.category == m_filterCategory)
        && (m_filterText.isEmpty()
            || e.description.contains(m_filterText, Qt::CaseInsensitive))) {
        const int row = m_events.size();
        beginInsertRows(QModelIndex(), row, row);
        m_events.append(e);
        endInsertRows();
    }
    return true;
}

bool EventModel::updateEvent(int row, const Event& e) {
    if (row < 0 || row >= m_events.size()) return false;
    if (!m_repo->update(e)) return false;

    if (e.date != m_filterDate
        || (!m_filterCategory.isEmpty() && e.category != m_filterCategory)
        || (!m_filterText.isEmpty()
            && !e.description.contains(m_filterText, Qt::CaseInsensitive))) {
        beginRemoveRows(QModelIndex(), row, row);
        m_events.removeAt(row);
        endRemoveRows();
    }
    else {
        m_events[row] = e;
        emit dataChanged(index(row), index(row));
    }
    return true;
}

bool EventModel::removeEvent(int row) {
    if (row < 0 || row >= m_events.size()) return false;
    if (!m_repo->remove(m_events[row].id)) return false;

    beginRemoveRows(QModelIndex(), row, row);
    m_events.removeAt(row);
    endRemoveRows();
    return true;
}

Event EventModel::eventAt(int row) const {
    return (row >= 0 && row < m_events.size()) ? m_events.at(row) : Event{};
}

QList<QDate> EventModel::getDatesWithEvents() const {
    QList<QDate> dates;
    QVector<Event> all = m_repo->loadAll();
    for (const Event& e : all) {
        if (!dates.contains(e.date))
            dates.append(e.date);
    }
    return dates;
}