#include "core/cityresolver.h"
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QUrlQuery>

CityResolver::CityResolver(QObject* parent) : QObject(parent) {
    m_manager = new QNetworkAccessManager(this);
}

void CityResolver::resolve(const QString& cityName) {
    QUrl url("https://nominatim.openstreetmap.org/search");
    QUrlQuery query;
    query.addQueryItem("q", cityName);
    query.addQueryItem("format", "json");
    query.addQueryItem("limit", "1");
    url.setQuery(query);

    QNetworkRequest request(url);
    // Nominatim требует User-Agent для работы
    request.setHeader(QNetworkRequest::UserAgentHeader, "DayPlanner/1.0");

    QNetworkReply* reply = m_manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred("Ошибка сети: " + reply->errorString());
            reply->deleteLater();
            return;
        }

        QByteArray data = reply->readAll();
        reply->deleteLater();

        QJsonDocument doc = QJsonDocument::fromJson(data);
        QJsonArray arr = doc.array();
        if (arr.isEmpty()) {
            emit errorOccurred("Город не найден");
            return;
        }

        QJsonObject obj = arr[0].toObject();
        double lat = obj["lat"].toString().toDouble();
        double lon = obj["lon"].toString().toDouble();
        QString name = obj["display_name"].toString().section(',', 0, 0); // Берем только название города

        emit resolved(lat, lon, name);
        });
}