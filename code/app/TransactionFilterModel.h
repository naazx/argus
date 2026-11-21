#pragma once

#include <QSortFilterProxyModel>

class TransactionFilterModel final : public QSortFilterProxyModel {
    Q_OBJECT

public:
    explicit TransactionFilterModel(QObject* parent = nullptr);

    void setSearchText(const QString& text);
    void setOnlySuspicious(bool only);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    template <typename Change>
    void changeRowsFilter(Change change);

    QString search_;
    bool onlySuspicious_ = false;
};
