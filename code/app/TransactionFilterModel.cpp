#include "TransactionFilterModel.h"

#include "TransactionTableModel.h"


TransactionFilterModel::TransactionFilterModel(QObject* parent)
    : QSortFilterProxyModel(parent)
{
}

template <typename Change>
void TransactionFilterModel::changeRowsFilter(Change change)
{
// Qt 6.10 replaced invalidateRowsFilter() with begin/endFilterChange()
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
    change();
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
#else
    change();
    invalidateRowsFilter();
#endif
}

void TransactionFilterModel::setSearchText(const QString& text)
{
    changeRowsFilter([&] { search_ = text.trimmed(); });
}

void TransactionFilterModel::setOnlySuspicious(bool only)
{
    changeRowsFilter([&] { onlySuspicious_ = only; });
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

    for (const int column : {TransactionTableModel::Id, TransactionTableModel::From, TransactionTableModel::To}) {
        const QString text = source->data(source->index(sourceRow, column, sourceParent)).toString();
        if (text.contains(search_, Qt::CaseInsensitive))
            return true;
    }
    return false;
}
