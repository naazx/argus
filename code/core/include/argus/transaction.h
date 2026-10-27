#pragma once

#include <string>

#include "argus/types.h"

namespace argus {

enum class TransactionType {
    Payment,    // оплата продавцю: from → to
    Transfer,   // переказ між рахунками: from → to
    Withdrawal, // зняття готівки: тільки from
    Deposit,    // поповнення готівкою: тільки to
};

std::string formatTransactionType(TransactionType type);

// "payment" / "transfer" / "withdrawal" / "deposit". Кидає ValidationError для невідомого значення.
TransactionType parseTransactionType(const std::string& text);

// Одна фінансова операція.
// Незмінна: сеттерів немає, а конструктор перевіряє дані, тому некоректна транзакція
// не може з'явитися в системі. Поля не const лише для того, щоб об'єкти можна було
// копіювати й сортувати.
class Transaction {
public:
    // Кидає ValidationError, якщо:
    //  - id порожній або сума не додатна;
    //  - для payment/transfer не вказано обидва рахунки або вони однакові;
    //  - для withdrawal вказано отримувача, а для deposit — відправника.
    Transaction(std::string id, Timestamp timestamp, AccountId from, AccountId to, Cents amount,
        TransactionType type);

    const std::string& id() const noexcept { return id_; }
    Timestamp timestamp() const noexcept { return timestamp_; }
    const AccountId& from() const noexcept { return from_; } // порожній для deposit
    const AccountId& to() const noexcept { return to_; }     // порожній для withdrawal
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
