#pragma once

#include <QWidget>

#include "Theme.h"
#include "Themeable.h"
#include "argus/labels.h"
#include "argus/report.h"
#include "argus/transaction_set.h"

class QCheckBox;
class QLabel;
class QLineEdit;
class QModelIndex;
class QTableView;
class QTextEdit;
class TransactionFilterModel;
class TransactionTableModel;

// Вкладка «Транзакції»: пошук і фільтр, таблиця з підсвіткою підозрілих рядків і картка з
// подробицями вибраної транзакції. Окремий віджет, а не частина MainWindow: у кожної вкладки
// своя відповідальність (S з SOLID), і головне вікно лише складає їх разом.
class TransactionsPage final : public QWidget, public Themeable {
    Q_OBJECT

public:
    explicit TransactionsPage(QWidget* parent = nullptr);

    // Показати дані. Об'єкти мають жити, доки сторінка їх показує; labels може бути nullptr.
    void setSource(const argus::TransactionSet* data, const argus::Report* report, const argus::Labels* labels);

    void applyTheme(const Theme& theme) override;

private:
    void showDetails(const QModelIndex& current);
    void updateShownCount();

    Theme theme_ = Theme::light();
    const argus::Report* report_ = nullptr;
    const argus::Labels* labels_ = nullptr;

    TransactionTableModel* model_ = nullptr;
    TransactionFilterModel* filter_ = nullptr;
    QLineEdit* search_ = nullptr;
    QCheckBox* onlySuspicious_ = nullptr;
    QLabel* shown_ = nullptr;
    QTableView* table_ = nullptr;
    QTextEdit* details_ = nullptr;
};
