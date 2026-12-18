// newsclient.h
// Клиент RSS-новостей Lenta.ru.
// Загружает ленту по сети и парсит заголовки/ссылки через QXmlStreamReader.
#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QList>
#include <QPair>

class NewsClient : public QObject {
    Q_OBJECT
public:
    explicit NewsClient(QObject* parent = nullptr);
    void fetchNews();

signals:
    void newsReady(const QList<QPair<QString, QString>>& items); // title, link
    void errorOccurred(const QString& error);

private:
    QNetworkAccessManager* m_manager = nullptr;
};