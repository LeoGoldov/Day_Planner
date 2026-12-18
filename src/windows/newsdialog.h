// newsdialog.h
// Окно списка новостей Lenta.ru.
// Отображает заголовки и ссылки, по двойному клику открывает ссылку в браузере.
#pragma once
#include <QDialog>
#include <QList>
#include <QPair>
#include <QString>

class QListWidget;

class NewsDialog : public QDialog {
    Q_OBJECT
public:
    explicit NewsDialog(const QList<QPair<QString, QString>>& items, QWidget* parent = nullptr);

private slots:
    void onItemActivated(int row);

private:
    QListWidget* m_list = nullptr;
    QList<QPair<QString, QString>> m_items;
};