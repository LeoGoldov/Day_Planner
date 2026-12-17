#include "core/weatherclient.h"
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>

WeatherClient::WeatherClient(QObject* parent) : QObject(parent) {
    m_manager = new QNetworkAccessManager(this);
}

void WeatherClient::fetchWeather(const QDate& date, double lat, double lon) {
    m_requestedDate = date;

    QString dateStr = date.toString("yyyy-MM-dd");
    // Вставляем lat и lon в запрос
    QUrl url(QString("https://api.open-meteo.com/v1/forecast?"
        "latitude=%1&longitude=%2"
        "&daily=temperature_2m_max,temperature_2m_min,weathercode"
        "&timezone=auto" // auto - часовой пояс по координатам
        "&start_date=%3&end_date=%3").arg(lat).arg(lon).arg(dateStr));

    QNetworkRequest request(url);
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
        if (doc.isNull() || !doc.isObject()) {
            emit errorOccurred("Ошибка парсинга JSON");
            return;
        }

        QJsonObject root = doc.object();
        QJsonObject daily = root["daily"].toObject();

        if (daily["temperature_2m_max"].toArray().isEmpty()) {
            emit errorOccurred("Нет данных о погоде на эту дату");
            return;
        }

        double tMax = daily["temperature_2m_max"].toArray()[0].toDouble();
        double tMin = daily["temperature_2m_min"].toArray()[0].toDouble();
        int code = daily["weathercode"].toArray()[0].toInt();

        QString condition = "Ясно";
        if (code >= 1 && code <= 3) condition = "Облачно";
        else if (code >= 45 && code <= 48) condition = "Туман";
        else if (code >= 51 && code <= 67) condition = "Дождь";
        else if (code >= 71 && code <= 77) condition = "Снег";
        else if (code >= 80 && code <= 82) condition = "Ливень";
        else if (code >= 95) condition = "Гроза";

        QString info = QString("Погода на %1: %2°C (мин %3°C), %4")
            .arg(m_requestedDate.toString("dd.MM.yyyy"))
            .arg(qRound(tMax))
            .arg(qRound(tMin))
            .arg(condition);

        emit weatherReady(info);
        });
}