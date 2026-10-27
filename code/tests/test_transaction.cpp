#include <doctest/doctest.h>

#include "argus/account.h"
#include "argus/errors.h"
#include "argus/transaction.h"

using namespace argus;

TEST_CASE("Transaction: коректні операції кожного типу")
{
    const Transaction payment("T1", 100, "ACC1", "SHOP", 12'550, TransactionType::Payment);
    CHECK(payment.id() == "T1");
    CHECK(payment.timestamp() == 100);
    CHECK(payment.from() == "ACC1");
    CHECK(payment.to() == "SHOP");
    CHECK(payment.amount() == 12'550);
    CHECK(payment.type() == TransactionType::Payment);

    CHECK_NOTHROW(Transaction("T2", 0, "ACC1", "ACC2", 1, TransactionType::Transfer));
    CHECK_NOTHROW(Transaction("T3", 0, "ACC1", "", 1, TransactionType::Withdrawal));
    CHECK_NOTHROW(Transaction("T4", 0, "", "ACC1", 1, TransactionType::Deposit));
}

TEST_CASE("Transaction: некоректна сума або id")
{
    CHECK_THROWS_AS(Transaction("T1", 0, "A", "B", 0, TransactionType::Payment), ValidationError);
    CHECK_THROWS_AS(Transaction("T1", 0, "A", "B", -100, TransactionType::Payment), ValidationError);
    CHECK_THROWS_AS(Transaction("", 0, "A", "B", 100, TransactionType::Payment), ValidationError);
}

TEST_CASE("Transaction: рахунки мають відповідати типу операції")
{
    CHECK_THROWS_AS(Transaction("T1", 0, "A", "A", 100, TransactionType::Transfer), ValidationError);
    CHECK_THROWS_AS(Transaction("T1", 0, "A", "", 100, TransactionType::Payment), ValidationError);
    CHECK_THROWS_AS(Transaction("T1", 0, "", "B", 100, TransactionType::Transfer), ValidationError);
    CHECK_THROWS_AS(Transaction("T1", 0, "A", "B", 100, TransactionType::Withdrawal), ValidationError);
    CHECK_THROWS_AS(Transaction("T1", 0, "", "", 100, TransactionType::Withdrawal), ValidationError);
    CHECK_THROWS_AS(Transaction("T1", 0, "A", "B", 100, TransactionType::Deposit), ValidationError);
}

TEST_CASE("TransactionType і AccountKind: перетворення з тексту і назад")
{
    for (auto type : {TransactionType::Payment, TransactionType::Transfer, TransactionType::Withdrawal,
             TransactionType::Deposit})
        CHECK(parseTransactionType(formatTransactionType(type)) == type);
    CHECK_THROWS_AS(parseTransactionType("refund"), ValidationError);
    CHECK_THROWS_AS(parseTransactionType("Payment"), ValidationError);

    for (auto kind : {AccountKind::Personal, AccountKind::Business, AccountKind::Merchant})
        CHECK(parseAccountKind(formatAccountKind(kind)) == kind);
    CHECK_THROWS_AS(parseAccountKind("vip"), ValidationError);
}

TEST_CASE("Account: обов'язкові поля")
{
    const Account account("ACC1", "Олена Іваненко", AccountKind::Personal);
    CHECK(account.id() == "ACC1");
    CHECK(account.owner() == "Олена Іваненко");
    CHECK(account.kind() == AccountKind::Personal);

    CHECK_THROWS_AS(Account("", "Хтось", AccountKind::Personal), ValidationError);
    CHECK_THROWS_AS(Account("ACC1", "", AccountKind::Personal), ValidationError);
}
