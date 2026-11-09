#pragma once

#include <QWidget>

#include "argus/labels.h"
#include "argus/report.h"
#include "argus/transaction_set.h"

class QModelIndex;
class QPlainTextEdit;
class QTableView;
class TransactionTableModel;

// Вкладка «Транзакції»: таблиця з підсвіткою підозрілих рядків і подробиці вибраної транзакції.
// Окремий віджет, а не частина MainWindow: у кожної вкладки своя відповідальність (S з SOLID),
// і головне вікно лише складає їх разом.
class TransactionsPage final : public QWidget {
    Q_OBJECT

public:
    explicit TransactionsPage(QWidget* parent = nullptr);

    // Показати дані. Об'єкти мають жити, доки сторінка їх показує; labels може бути nullptr.
    void setSource(const argus::TransactionSet* data, const argus::Report* report, const argus::Labels* labels);

private:
    void showDetails(const QModelIndex& current);

    const argus::Report* report_ = nullptr;
    const argus::Labels* labels_ = nullptr;
    TransactionTableModel* model_ = nullptr;
    QTableView* table_ = nullptr;
    QPlainTextEdit* details_ = nullptr;
};
