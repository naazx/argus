#pragma once

#include <string>

#include "argus/types.h"

namespace argus {

enum class TransactionType {
    Payment,
    Transfer,
    Withdrawal,
    Deposit,
};

std::string formatTransactionType(TransactionType type);

TransactionType parseTransactionType(const std::string& text);

class Transaction {
public:
    Transaction(std::string id, Timestamp timestamp, AccountId from, AccountId to, Cents amount,
        TransactionType type);

    const std::string& id() const noexcept { return id_; }
    Timestamp timestamp() const noexcept { return timestamp_; }
    const AccountId& from() const noexcept { return from_; }
    const AccountId& to() const noexcept { return to_; }
    Cents amount() const noexcept { return amount_; }
    TransactionType type() const noexcept { return type_; }

private:
    void validate() const;

    std::string id_;
    Timestamp timestamp_;
    AccountId from_;
    AccountId to_;
    Cents amount_;
    TransactionType type_;
};

} // namespace argus
