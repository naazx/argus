#include "TransactionFilterModel.h"

#include "TransactionTableModel.h"

TransactionFilterModel::TransactionFilterModel(QObject* parent)
    : QSortFilterProxyModel(parent)
{
}

void TransactionFilterModel::setSearchText(const QString& text)
{
    // begin/endFilterChange: «умова змінюється — після неї перевір рядки заново».
    // Таблиця оновиться сама.
    beginFilterChange();
    search_ = text.trimmed();
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
}

void TransactionFilterModel::setOnlySuspicious(bool only)
{
    beginFilterChange();
    onlySuspicious_ = only;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
}

bool TransactionFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    const QAbstractItemModel* source = sourceModel();
    if (onlySuspicious_) {
        const QModelIndex any = source->index(sourceRow, TransactionTableModel::Id, sourceParent);
        if (!source->data(any, TransactionTableModel::SuspiciousRole).toBool())
            return false;
    }
    if (search_.isEmpty())
        return true;

    // Шукаємо в id, «від» і «кому» без урахування регістру: «p01» знайде P012.
    for (const int column : {TransactionTableModel::Id, TransactionTableModel::From, TransactionTableModel::To}) {
        const QString text = source->data(source->index(sourceRow, column, sourceParent)).toString();
        if (text.contains(search_, Qt::CaseInsensitive))
            return true;
    }
    return false;
}
