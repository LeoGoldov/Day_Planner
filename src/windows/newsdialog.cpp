#include "windows/newsdialog.h"
#include <QListWidget>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QDesktopServices>
#include <QUrl>
#include <QFont>

NewsDialog::NewsDialog(const QList<QPair<QString, QString>>& items, QWidget* parent)
    : QDialog(parent), m_items(items) {

    setWindowTitle("Новости Lenta.ru");
    resize(560, 600);

    m_list = new QListWidget(this);
    m_list->setWordWrap(true);
    m_list->setAlternatingRowColors(false);
    m_list->setSpacing(6);

    for (int i = 0; i < items.size(); ++i) {
        const QString title = items[i].first;
        const QString link = items[i].second;

        auto* item = new QListWidgetItem(
            QString("%1. %2\n%3").arg(i + 1).arg(title, link), m_list);
        item->setData(Qt::UserRole, link);
        item->setToolTip("Двойной клик — открыть в браузере");

        QFont f = item->font();
        f.setPointSize(f.pointSize() + 1);
        item->setFont(f);
    }

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_list);
    layout->addWidget(buttons);

    connect(m_list, &QListWidget::itemDoubleClicked, this,
        [this](QListWidgetItem* it) {
            onItemActivated(m_list->row(it));
        });
}

void NewsDialog::onItemActivated(int row) {
    if (row < 0 || row >= m_items.size()) return;
    const QString link = m_items[row].second;
    if (!link.isEmpty())
        QDesktopServices::openUrl(QUrl(link));
}