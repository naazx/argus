#pragma once

#include <cstddef>
#include <vector>

#include "argus/account.h"
#include "argus/transaction.h"

namespace argus {

// Доступ до вже відомих транзакцій тільки для читання.
// Правила аналізу отримуватимуть саме цей інтерфейс, тому не зможуть змінити дані.
class TransactionHistory {
public:
    using TransactionList = std::vector<const Transaction*>;

    virtual ~TransactionHistory() = default;

    // nullptr, якщо рахунку з таким id немає.
    virtual const Account* findAccount(const AccountId& id) const = 0;

    // Операції, де рахунок є відправником / отримувачем, у порядку часу.
    // Для рахунку без операцій повертається порожній список.
    virtual const TransactionList& outgoing(const AccountId& id) const = 0;
    virtual const TransactionList& incoming(const AccountId& id) const = 0;

    virtual std::size_t transactionCount() const = 0;
};

} // namespace argus
