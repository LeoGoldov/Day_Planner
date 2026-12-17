#include "core/eventimporter.h"
#include "core/eventrepository.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QThread>
#include <QDebug>

EventImporter::EventImporter(EventRepository* repo, QObject* parent)
    : QObject(parent), m_repo(repo) {}

void EventImporter::cancel() {
    m_cancelRequested = true; // Атомарно меняем флаг
}

void EventImporter::importFile(const QString& filePath) {
    m_cancelRequested = false;
    qDebug() << "[IMPORT] Начало в потоке:" << QThread::currentThread();

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        emit errorOccurred("Не удалось открыть файл");
        return;
    }

    // Читаем JSON массив
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isArray()) {
        emit errorOccurred("Неверный формат JSON (ожидался массив)");
        return;
    }

    QJsonArray arr = doc.array();
    int total = arr.size();
    int added = 0;
    int lastPercent = -1;

    for (int i = 0; i < total; ++i) {
        if (m_cancelRequested) {
            emit finished(added); // Завершаем досрочно
            return;
        }

        QJsonObject obj = arr[i].toObject();
        Event e;
        e.date = QDate::fromString(obj["date"].toString(), Qt::ISODate);
        e.time = QTime::fromString(obj["time"].toString(), "HH:mm");
        e.description = obj["description"].toString();
        e.category = obj["category"].toString();

        if (e.isValid() && m_repo->insert(e)) {
            added++;
        }

        // Обновляем прогресс (не чаще 1 раза на процент)
        int percent = int((i + 1) * 100 / total);
        if (percent != lastPercent) {
            lastPercent = percent;
            emit progressChanged(percent);
        }
    }

    emit progressChanged(100);
    emit finished(added);
}