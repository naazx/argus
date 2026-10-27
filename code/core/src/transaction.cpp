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
        "невідомий тип операції «" + text + "» (очікується payment, transfer, withdrawal або deposit)");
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
        throw ValidationError("порожній ідентифікатор транзакції");

    const auto fail = [this](const std::string& reason) { return ValidationError("транзакція " + id_ + ": " + reason); };

    if (amount_ <= 0)
        throw fail("сума має бути додатною");

    switch (type_) {
    case TransactionType::Payment:
    case TransactionType::Transfer:
        if (from_.empty() || to_.empty())
            throw fail("для " + formatTransactionType(type_) + " потрібні і відправник, і отримувач");
        if (from_ == to_)
            throw fail("відправник і отримувач збігаються");
        break;
    case TransactionType::Withdrawal:
        if (from_.empty())
            throw fail("для withdrawal потрібен рахунок, з якого знімають гроші");
        if (!to_.empty())
            throw fail("у withdrawal не може бути отримувача");
        break;
    case TransactionType::Deposit:
        if (to_.empty())
            throw fail("для deposit потрібен рахунок, який поповнюють");
        if (!from_.empty())
            throw fail("у deposit не може бути відправника");
        break;
    }
}

} // namespace argus
