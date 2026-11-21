#include "argus/transaction.h"

#include <utility>

#include "argus/errors.h"

namespace argus {

std::string formatTransactionType(TransactionType type)
{
    switch (type) {
    case TransactionType::Payment: return "payment";
    case TransactionType::Transfer: return "transfer";
    case TransactionType::Withdrawal: return "withdrawal";
    case TransactionType::Deposit: return "deposit";
    }
    return "unknown";
}

TransactionType parseTransactionType(const std::string& text)
{
    if (text == "payment")
        return TransactionType::Payment;
    if (text == "transfer")
        return TransactionType::Transfer;
    if (text == "withdrawal")
        return TransactionType::Withdrawal;
    if (text == "deposit")
        return TransactionType::Deposit;
    throw ValidationError(
        "unknown transaction type '" + text + "' (expected payment, transfer, withdrawal or deposit)");
}

Transaction::Transaction(std::string id, Timestamp timestamp, AccountId from, AccountId to, Cents amount,
    TransactionType type)
    : id_(std::move(id))
    , timestamp_(timestamp)
    , from_(std::move(from))
    , to_(std::move(to))
    , amount_(amount)
    , type_(type)
{
    validate();
}

void Transaction::validate() const
{
    if (id_.empty())
        throw ValidationError("empty transaction id");

    const auto fail = [this](const std::string& reason) { return ValidationError("transaction " + id_ + ": " + reason); };

    if (amount_ <= 0)
        throw fail("amount must be positive");

    switch (type_) {
    case TransactionType::Payment:
    case TransactionType::Transfer:
        if (from_.empty() || to_.empty())
            throw fail(formatTransactionType(type_) + " needs both a sender and a recipient");
        if (from_ == to_)
            throw fail("sender and recipient are the same");
        break;
    case TransactionType::Withdrawal:
        if (from_.empty())
            throw fail("withdrawal needs the account to withdraw from");
        if (!to_.empty())
            throw fail("withdrawal cannot have a recipient");
        break;
    case TransactionType::Deposit:
        if (to_.empty())
            throw fail("deposit needs the account to deposit to");
        if (!from_.empty())
            throw fail("deposit cannot have a sender");
        break;
    }
}

} // namespace argus
