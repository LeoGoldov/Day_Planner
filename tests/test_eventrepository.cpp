#include <QtTest/QtTest>
#include <QDir>
#include <QFile>
#include "core/eventrepository.h"

class TestEventRepository : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void testInsertAndLoad();
    void testUpdate();
    void testRemove();
    void cleanupTestCase();

private:
    QString m_dbPath;
    EventRepository* m_repo = nullptr;
};

void TestEventRepository::initTestCase() {
    m_dbPath = QDir::tempPath() + "/dayplanner_test.db";
    QFile::remove(m_dbPath);
    m_repo = new EventRepository(m_dbPath);
    QVERIFY(m_repo->open());
}

void TestEventRepository::testInsertAndLoad() {
    Event e;
    e.date = QDate(2026, 12, 17);
    e.time = QTime(14, 30);
    e.description = "Тестовое событие";
    e.category = "Работа";

    QVERIFY(m_repo->insert(e));
    QVERIFY(e.id > 0);

    QVector<Event> all = m_repo->loadAll();
    QCOMPARE(all.size(), 1);
    QCOMPARE(all[0].description, QString("Тестовое событие"));
    QCOMPARE(all[0].date, QDate(2026, 12, 17));
    QCOMPARE(all[0].time, QTime(14, 30));
}

void TestEventRepository::testUpdate() {
    QVector<Event> all = m_repo->loadAll();
    QVERIFY(!all.isEmpty());
    Event e = all[0];
    e.description = "Обновлённое событие";
    QVERIFY(m_repo->update(e));

    QVector<Event> after = m_repo->loadAll();
    QCOMPARE(after[0].description, QString("Обновлённое событие"));
}

void TestEventRepository::testRemove() {
    QVector<Event> all = m_repo->loadAll();
    QVERIFY(!all.isEmpty());
    QVERIFY(m_repo->remove(all[0].id));
    QVERIFY(m_repo->loadAll().isEmpty());
}

void TestEventRepository::cleanupTestCase() {
    m_repo->close();
    delete m_repo;
    QFile::remove(m_dbPath);
}

QTEST_MAIN(TestEventRepository)

#include "test_eventrepository.moc"