// eventdialog.h
// Диалог добавления и редактирования события.
// Содержит поля даты, времени, описания и категории, валидацию и управление категориями.
#pragma once
#include <QDialog>
#include "core/event.h"

class QDateEdit;
class QTimeEdit;
class QLineEdit;
class QComboBox;
class QPushButton;

class EventDialog : public QDialog {
    Q_OBJECT
public:
    explicit EventDialog(QWidget* parent = nullptr);
    explicit EventDialog(const Event& e, QWidget* parent = nullptr);
    Event event() const;

private slots:
    void onAddCategory();
    void onRemoveCategory();

private:
    void setupUi();
    void loadCategories();
    void saveCategories();

    QDateEdit* m_date = nullptr;
    QTimeEdit* m_time = nullptr;
    QLineEdit* m_desc = nullptr;
    QComboBox* m_cat = nullptr;
    QPushButton* m_addCatBtn = nullptr;
    QPushButton* m_removeCatBtn = nullptr;
};