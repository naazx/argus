#pragma once

#include <QAbstractTableModel>
#include <QColor>
#include <QFont>
#include <QIcon>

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

    // Власна роль даних: «чи підозріла транзакція». Нею користується фільтр «Лише підозрілі».
    static constexpr int SuspiciousRole = Qt::UserRole + 1;

    explicit TransactionTableModel(QObject* parent = nullptr);

    // Показати інші дані (або нічого, якщо nullptr). Об'єкти мають жити, доки модель їх
    // показує. labels може бути nullptr: тоді колонка «Насправді» порожня.
    void setSource(const argus::TransactionSet* data, const argus::Report* report, const argus::Labels* labels);

    // Кольори з теми: фон підозрілих рядків, позначка-крапка, колір назв правил і сценаріїв.
    // Модель не знає про клас Theme — отримує лише кольори (менше залежностей).
    void setColors(const QColor& suspiciousBackground, const QColor& danger, const QColor& accent);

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

    QColor suspiciousBackground_ = QColor(255, 59, 48, 70);
    QColor danger_ = Qt::red;
    QColor accent_ = QColor(217, 119, 6);
    QIcon dangerDot_;  // маленька червона крапка біля id підозрілої транзакції
    QFont numberFont_; // цифри однакової ширини для часу й сум
};
