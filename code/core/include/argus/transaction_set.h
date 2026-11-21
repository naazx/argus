#pragma once

#include <deque>
#include <string>
#include <unordered_map>

#include "argus/transaction_history.h"

namespace argus {

class TransactionSet final : public TransactionHistory {
public:
    TransactionSet() = default;

    TransactionSet(const TransactionSet&) = delete;
    TransactionSet& operator=(const TransactionSet&) = delete;
    TransactionSet(TransactionSet&&) = default;
    TransactionSet& operator=(TransactionSet&&) = default;

    void addAccount(Account account);

    void add(Transaction transaction);

    void checkCanAdd(const Transaction& transaction) const;

    const Transaction* findTransaction(const std::string& id) const;

    const Account* findAccount(const AccountId& id) const override;
    const TransactionList& outgoing(const AccountId& id) const override;
    const TransactionList& incoming(const AccountId& id) const override;
    std::size_t transactionCount() const override { return transactions_.size(); }

    const std::deque<Transaction>& transactions() const noexcept { return transactions_; }
    const std::unordered_map<AccountId, Account>& accounts() const noexcept { return accounts_; }

private:
    void requireKnownAccount(const AccountId& id, const Transaction& transaction) const;
    static const TransactionList& listOrEmpty(
        const std::unordered_map<AccountId, TransactionList>& index, const AccountId& id);

    std::deque<Transaction> transactions_;
    std::unordered_map<AccountId, Account> accounts_;
    std::unordered_map<AccountId, TransactionList> outgoing_;
    std::unordered_map<AccountId, TransactionList> incoming_;
    std::unordered_map<std::string, const Transaction*> byId_; // deque never moves elements, so the pointers stay valid
};

} // namespace argus
