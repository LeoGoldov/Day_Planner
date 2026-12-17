#include "core/newsclient.h"
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QXmlStreamReader>
#include <QUrl>
#include <QDebug>

NewsClient::NewsClient(QObject* parent) : QObject(parent) {
    m_manager = new QNetworkAccessManager(this);
}

void NewsClient::fetchNews() {
    QNetworkRequest request(QUrl("https://lenta.ru/rss/"));
    request.setHeader(QNetworkRequest::UserAgentHeader, "DayPlanner/1.0");

    QNetworkReply* reply = m_manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred("Ошибка сети: " + reply->errorString());
            reply->deleteLater();
            return;
        }

        QXmlStreamReader xml(reply->readAll());
        reply->deleteLater();

        QList<QPair<QString, QString>> items;
        QString currentTitle, currentLink;
        bool inItem = false;

        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isStartElement()) {
                if (xml.name() == "item") {
                    inItem = true;
                    currentTitle.clear();
                    currentLink.clear();
                }
                else if (inItem && xml.name() == "title") {
                    currentTitle = xml.readElementText();
                }
                else if (inItem && xml.name() == "link") {
                    currentLink = xml.readElementText();
                }
            }
            else if (xml.isEndElement() && xml.name() == "item") {
                if (!currentTitle.isEmpty()) {
                    items.append({ currentTitle, currentLink });
                }
                inItem = false;
            }
        }

        if (xml.hasError()) {
            emit errorOccurred("Ошибка парсинга RSS: " + xml.errorString());
            return;
        }

        emit newsReady(items);
        });
}