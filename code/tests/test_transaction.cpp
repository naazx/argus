#include <doctest/doctest.h>

#include "argus/account.h"
#include "argus/errors.h"
#include "argus/transaction.h"

using namespace argus;

TEST_CASE("Transaction: valid transactions of every type")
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

TEST_CASE("Transaction: invalid amount or id")
{
    CHECK_THROWS_AS(Transaction("T1", 0, "A", "B", 0, TransactionType::Payment), ValidationError);
    CHECK_THROWS_AS(Transaction("T1", 0, "A", "B", -100, TransactionType::Payment), ValidationError);
    CHECK_THROWS_AS(Transaction("", 0, "A", "B", 100, TransactionType::Payment), ValidationError);
}

TEST_CASE("Transaction: accounts must match the transaction type")
{
    CHECK_THROWS_AS(Transaction("T1", 0, "A", "A", 100, TransactionType::Transfer), ValidationError);
    CHECK_THROWS_AS(Transaction("T1", 0, "A", "", 100, TransactionType::Payment), ValidationError);
    CHECK_THROWS_AS(Transaction("T1", 0, "", "B", 100, TransactionType::Transfer), ValidationError);
    CHECK_THROWS_AS(Transaction("T1", 0, "A", "B", 100, TransactionType::Withdrawal), ValidationError);
    CHECK_THROWS_AS(Transaction("T1", 0, "", "", 100, TransactionType::Withdrawal), ValidationError);
    CHECK_THROWS_AS(Transaction("T1", 0, "A", "B", 100, TransactionType::Deposit), ValidationError);
}

TEST_CASE("TransactionType and AccountKind: to text and back")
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

TEST_CASE("Account: required fields")
{
    const Account account("ACC1", "Olena Ivanenko", AccountKind::Personal);
    CHECK(account.id() == "ACC1");
    CHECK(account.owner() == "Olena Ivanenko");
    CHECK(account.kind() == AccountKind::Personal);

    CHECK_THROWS_AS(Account("", "Someone", AccountKind::Personal), ValidationError);
    CHECK_THROWS_AS(Account("ACC1", "", AccountKind::Personal), ValidationError);
}
