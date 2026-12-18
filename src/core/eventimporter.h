// eventimporter.h
// Фоновый импорт JSON в отдельном потоке (QThread + moveToThread).
// Испускает прогресс и завершение; поддерживает потокобезопасную отмену.
#pragma once
#include <QObject>
#include <QString>
#include <atomic>

class EventRepository;

class EventImporter : public QObject {
    Q_OBJECT
public:
    explicit EventImporter(EventRepository* repo, QObject* parent = nullptr);

public slots:
    void importFile(const QString& filePath);
    void cancel(); // Потокобезопасная отмена

signals:
    void progressChanged(int percent);
    void finished(int addedCount);
    void errorOccurred(const QString& message);

private:
    EventRepository* m_repo = nullptr;
    std::atomic<bool> m_cancelRequested{ false }; // Флаг отмены
};