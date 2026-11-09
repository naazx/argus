#pragma once

#include <QSortFilterProxyModel>

// Фільтр для таблиці транзакцій: пошук за id і рахунками та «лише підозрілі».
//
// Проміжна модель (proxy): стоїть між справжньою моделлю і таблицею, нічого не копіює, а лише
// вирішує, які рядки показати. Нащадок QSortFilterProxyModel, що перевизначає один віртуальний
// метод filterAcceptsRow, — знову Template Method, цього разу всередині Qt.
class TransactionFilterModel final : public QSortFilterProxyModel {
    Q_OBJECT

public:
    explicit TransactionFilterModel(QObject* parent = nullptr);

    void setSearchText(const QString& text);
    void setOnlySuspicious(bool only);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    QString search_;
    bool onlySuspicious_ = false;
};
