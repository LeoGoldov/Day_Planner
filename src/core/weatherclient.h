// weatherclient.h
// Асинхронный HTTP-клиент погоды (Open-Meteo).
// Получает координаты, парсит JSON, испускает weatherReady/errorOccurred.
#pragma once
#include <QObject>
#include <QNetworkAccessManager>

class WeatherClient : public QObject {
    Q_OBJECT
public:
    explicit WeatherClient(QObject* parent = nullptr);

    // Теперь передаем координаты!
    void fetchWeather(const QDate& date, double lat, double lon);

signals:
    void weatherReady(const QString& info);
    void errorOccurred(const QString& error);

private:
    QNetworkAccessManager* m_manager = nullptr;
    QDate m_requestedDate;
};