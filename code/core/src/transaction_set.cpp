#include "argus/transaction_set.h"

#include <utility>

#include "argus/datetime.h"
#include "argus/errors.h"

namespace argus {

void TransactionSet::addAccount(Account account)
{
    const AccountId id = account.id();
    if (!accounts_.emplace(id, std::move(account)).second)
        throw ValidationError("account " + id + " already exists");
}

void TransactionSet::add(Transaction transaction)
{
    checkCanAdd(transaction);

    const Transaction& stored = transactions_.emplace_back(std::move(transaction));
    byId_.emplace(stored.id(), &stored);
    if (!stored.from().empty())
        outgoing_[stored.from()].push_back(&stored);
    if (!stored.to().empty())
        incoming_[stored.to()].push_back(&stored);
}

void TransactionSet::checkCanAdd(const Transaction& transaction) const
{
    if (byId_.count(transaction.id()) != 0)
        throw ValidationError("transaction " + transaction.id() + " already exists");
    if (!transactions_.empty() && transaction.timestamp() < transactions_.back().timestamp())
        throw ValidationError("transaction " + transaction.id() + " (" + formatTimestamp(transaction.timestamp())
            + ") is earlier than the previous one (" + formatTimestamp(transactions_.back().timestamp()) + ")");
    if (!transaction.from().empty())
        requireKnownAccount(transaction.from(), transaction);
    if (!transaction.to().empty())
        requireKnownAccount(transaction.to(), transaction);
}

const Transaction* TransactionSet::findTransaction(const std::string& id) const
{
    const auto it = byId_.find(id);
    return it == byId_.end() ? nullptr : it->second;
}

const Account* TransactionSet::findAccount(const AccountId& id) const
{
    const auto it = accounts_.find(id);
    return it == accounts_.end() ? nullptr : &it->second;
}

const TransactionHistory::TransactionList& TransactionSet::outgoing(const AccountId& id) const
{
    return listOrEmpty(outgoing_, id);
}

const TransactionHistory::TransactionList& TransactionSet::incoming(const AccountId& id) const
{
    return listOrEmpty(incoming_, id);
}

void TransactionSet::requireKnownAccount(const AccountId& id, const Transaction& transaction) const
{
    if (accounts_.count(id) == 0)
        throw ValidationError("transaction " + transaction.id() + ": unknown account " + id);
}

const TransactionHistory::TransactionList& TransactionSet::listOrEmpty(
    const std::unordered_map<AccountId, TransactionList>& index, const AccountId& id)
{
    static const TransactionList kEmpty;
    const auto it = index.find(id);
    return it == index.end() ? kEmpty : it->second;
}

} // namespace argus
