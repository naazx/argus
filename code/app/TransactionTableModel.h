#pragma once

#include <QAbstractTableModel>

#include "argus/labels.h"
#include "argus/report.h"
#include "argus/transaction_set.h"

// Модель таблиці транзакцій для QTableView.
//
// У Qt таблиця (view) не зберігає даних: вона питає модель «скільки рядків?», «що показати
// в клітинці (2, 4)?», «яким кольором?». Модель — нащадок QAbstractTableModel, який
// перевизначає ці віртуальні методи. Це поділ Model/View: ті самі дані можна показати
// різними view, а view не знає, звідки дані.
//
// Модель не володіє даними: вона лише дивиться на TransactionSet, Report і Labels, якими
// володіє MainWindow. Тому зберігає вказівники на const.
class TransactionTableModel final : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column { Id, Time, From, To, Amount, Type, Rules, Scenario, ColumnCount };

    explicit TransactionTableModel(QObject* parent = nullptr);

    // Показати інші дані (або нічого, якщо nullptr). Об'єкти мають жити, доки модель їх
    // показує. labels може бути nullptr: тоді колонка «Насправді» порожня.
    void setSource(const argus::TransactionSet* data, const argus::Report* report, const argus::Labels* labels);

    // Транзакція в рядку row; nullptr, якщо такого рядка немає.
    const argus::Transaction* transactionAt(int row) const;

    // Віртуальні методи QAbstractTableModel, які викликає QTableView.
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    QVariant displayText(const argus::Transaction& transaction, int column) const;
    QString ruleNames(const argus::Transaction& transaction) const;
    QString reasons(const argus::Transaction& transaction) const;

    const argus::TransactionSet* data_ = nullptr;
    const argus::Report* report_ = nullptr;
    const argus::Labels* labels_ = nullptr;
};
