// cityresolver.h
// Геокодер Nominatim: превращает название города в координаты (lat, lon).
// Испускает resolved(lat, lon, name) или errorOccurred.
#pragma once
#include <QObject>
#include <QNetworkAccessManager>

class CityResolver : public QObject {
    Q_OBJECT
public:
    explicit CityResolver(QObject* parent = nullptr);

    // Ищем координаты по названию города
    void resolve(const QString& cityName);

signals:
    void resolved(double lat, double lon, const QString& displayName);
    void errorOccurred(const QString& error);

private:
    QNetworkAccessManager* m_manager = nullptr;
};