#pragma once

#include <QAbstractTableModel>
#include <QColor>
#include <QFont>
#include <QIcon>

#include "argus/labels.h"
#include "argus/report.h"
#include "argus/transaction_set.h"

class TransactionTableModel final : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column { Id, Time, From, To, Amount, Type, Rules, Scenario, ColumnCount };

    static constexpr int SuspiciousRole = Qt::UserRole + 1;

    explicit TransactionTableModel(QObject* parent = nullptr);

    void setSource(const argus::TransactionSet* data, const argus::Report* report, const argus::Labels* labels);

    void setColors(const QColor& suspiciousBackground, const QColor& danger, const QColor& accent);

    const argus::Transaction* transactionAt(int row) const;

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
    QIcon dangerDot_;
    QFont numberFont_;
};
