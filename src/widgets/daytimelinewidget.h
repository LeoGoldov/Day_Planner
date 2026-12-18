// daytimelinewidget.h
// Кастомный виджет шкалы суток (00:00–23:00) на QPainter.
// Рисует события полосами по времени, поддерживает клик по полосе и темы.

#pragma once
#include <QWidget>
#include "models/eventmodel.h"

class DayTimelineWidget : public QWidget {
    Q_OBJECT
public:
    explicit DayTimelineWidget(EventModel* model, QWidget* parent = nullptr);
    void setDarkTheme(bool dark); // <-- добавить

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

signals:
    void eventClicked(int row);

private:
    int rowAt(const QPoint& pos) const;
    EventModel* m_model = nullptr;
    QVector<QRect> m_hitRects;
    bool m_darkTheme = false; // <-- добавить
};