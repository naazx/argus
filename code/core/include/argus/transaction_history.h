#pragma once

#include <cstddef>
#include <vector>

#include "argus/account.h"
#include "argus/transaction.h"

namespace argus {

class TransactionHistory {
public:
    using TransactionList = std::vector<const Transaction*>;

    virtual ~TransactionHistory() = default;

    virtual const Account* findAccount(const AccountId& id) const = 0;

    virtual const TransactionList& outgoing(const AccountId& id) const = 0;
    virtual const TransactionList& incoming(const AccountId& id) const = 0;

    virtual std::size_t transactionCount() const = 0;
};

} // namespace argus
