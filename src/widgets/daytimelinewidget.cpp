#include "widgets/daytimelinewidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QPaintEvent>

namespace {
    constexpr int kPad = 12;          // отступ по краям
    constexpr int kHours = 24;        // часов в сутках
    constexpr int kLeftMargin = 50;   // место под подписи часов
    constexpr int kTopMargin = 20;    // верхний отступ
    constexpr int kBottomMargin = 20; // нижний отступ
    constexpr int kBarOffset = 5;     // отступ полосы от левой границы
    constexpr int kBarHeightDelta = 2; // вычитается из высоты полосы
    constexpr int kAlphaLight = 60;   // прозрачность в светлой теме
    constexpr int kAlphaDark = 90;    // прозрачность в тёмной теме
}

DayTimelineWidget::DayTimelineWidget(EventModel* model, QWidget* parent)
    : QWidget(parent), m_model(model) {
    setMinimumSize(300, 400);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    connect(m_model, &QAbstractItemModel::dataChanged, this, [this] { update(); });
    connect(m_model, &QAbstractItemModel::rowsInserted, this, [this] { update(); });
    connect(m_model, &QAbstractItemModel::rowsRemoved, this, [this] { update(); });
    connect(m_model, &QAbstractItemModel::modelReset, this, [this] { update(); });
}

void DayTimelineWidget::setDarkTheme(bool dark) {
    m_darkTheme = dark;
    update();
}

void DayTimelineWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Фон: тёмный или светлый в зависимости от темы
    const QColor bgColor = m_darkTheme ? QColor(30, 30, 30) : QColor(240, 242, 245);
    p.fillRect(rect(), bgColor);

    const int topMargin = 20;
    const int bottomMargin = 20;
    const int hourHeight = qMax(1, (height() - topMargin - bottomMargin) / 24);
    const int leftMargin = 50;

    const QColor gridColor = m_darkTheme ? QColor(70, 70, 70) : QColor(220, 220, 220);
    const QColor labelColor = m_darkTheme ? QColor(200, 200, 200) : QColor(100, 100, 100);
    const QColor textColor = m_darkTheme ? QColor(230, 230, 230) : Qt::black;

    QFont font = p.font();
    font.setPointSize(8);
    p.setFont(font);

    for (int h = 0; h <= 24; ++h) {
        const int y = topMargin + h * hourHeight;
        p.setPen(QPen(gridColor, 1, Qt::DashLine));
        p.drawLine(leftMargin, y, width(), y);
        if (h < 24) {
            p.setPen(labelColor);
            p.drawText(QRect(0, y - 10, leftMargin - 5, 20),
                Qt::AlignRight | Qt::AlignVCenter,
                QString("%1:00").arg(h, 2, 10, QChar('0')));
        }
    }

    m_hitRects.clear();
    m_hitRects.reserve(m_model->rowCount());

    for (int row = 0; row < m_model->rowCount(); ++row) {
        Event e = m_model->eventAt(row);
        const int y = topMargin + e.time.hour() * hourHeight
            + (e.time.minute() * hourHeight / 60);
        const int h = hourHeight;
        const QRect r(leftMargin + 5, y, width() - leftMargin - 10, h - 2);

        QColor base = QColor(52, 152, 219);
        if (e.category == "Личное")      base = QColor(46, 204, 113);
        else if (e.category == "Учёба")  base = QColor(155, 89, 182);
        else if (e.category == "Спорт")  base = QColor(230, 126, 34);

        QColor fill = base;
        fill.setAlpha(m_darkTheme ? 90 : 60);

        p.setPen(QPen(base, 2));
        p.setBrush(fill);
        p.drawRoundedRect(r, 4, 4);

        p.setPen(textColor);
        p.drawText(r.adjusted(8, 0, -8, 0),
            Qt::AlignVCenter | Qt::AlignLeft,
            QString("%1  %2").arg(e.time.toString("HH:mm"), e.description));

        m_hitRects.append(r);
    }
}

void DayTimelineWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        int row = rowAt(event->position().toPoint());
        if (row >= 0) emit eventClicked(row);
    }
}

int DayTimelineWidget::rowAt(const QPoint& pos) const {
    for (int i = 0; i < m_hitRects.size(); ++i)
        if (m_hitRects[i].contains(pos)) return i;
    return -1;
}