#include <doctest/doctest.h>

#include <string>
#include <utility>

#include "argus/errors.h"
#include "argus/transaction_set.h"

using namespace argus;

namespace {

TransactionSet makeSetWithAccounts()
{
    TransactionSet set;
    set.addAccount(Account("ACC1", "Олена", AccountKind::Personal));
    set.addAccount(Account("ACC2", "Петро", AccountKind::Personal));
    set.addAccount(Account("SHOP", "Кав'ярня", AccountKind::Merchant));
    return set;
}

Transaction payment(const std::string& id, Timestamp time, const AccountId& from = "ACC1")
{
    return Transaction(id, time, from, "SHOP", 100, TransactionType::Payment);
}

} // namespace

TEST_CASE("TransactionSet: індекси вихідних і вхідних операцій")
{
    TransactionSet set = makeSetWithAccounts();
    set.add(payment("T1", 10));
    set.add(Transaction("T2", 20, "ACC2", "ACC1", 500, TransactionType::Transfer));
    set.add(payment("T3", 30));

    CHECK(set.transactionCount() == 3);

    const auto& out = set.outgoing("ACC1");
    REQUIRE(out.size() == 2);
    CHECK(out[0]->id() == "T1"); // у порядку часу
    CHECK(out[1]->id() == "T3");

    const auto& in = set.incoming("ACC1");
    REQUIRE(in.size() == 1);
    CHECK(in[0]->id() == "T2");

    CHECK(set.incoming("SHOP").size() == 2);
}

TEST_CASE("TransactionSet: рахунок без операцій і невідомий рахунок")
{
    const TransactionSet set = makeSetWithAccounts();
    CHECK(set.outgoing("ACC2").empty());
    CHECK(set.outgoing("NOPE").empty());
    CHECK(set.findAccount("ACC1") != nullptr);
    CHECK(set.findAccount("NOPE") == nullptr);
}

TEST_CASE("TransactionSet: відхиляє некоректні операції")
{
    TransactionSet set = makeSetWithAccounts();
    set.add(payment("T1", 100));

    SUBCASE("повторний id") { CHECK_THROWS_AS(set.add(payment("T1", 200)), ValidationError); }
    SUBCASE("невідомий рахунок") { CHECK_THROWS_AS(set.add(payment("T2", 200, "GHOST")), ValidationError); }
    SUBCASE("час раніший за попередню операцію") { CHECK_THROWS_AS(set.add(payment("T2", 99)), ValidationError); }
    SUBCASE("повторний рахунок")
    {
        CHECK_THROWS_AS(set.addAccount(Account("ACC1", "Двійник", AccountKind::Personal)), ValidationError);
    }

    // Невдала спроба не повинна залишати слідів у наборі.
    CHECK(set.transactionCount() == 1);
    CHECK(set.outgoing("ACC1").size() == 1);
}

TEST_CASE("TransactionSet: однаковий час дозволений")
{
    TransactionSet set = makeSetWithAccounts();
    set.add(payment("T1", 100));
    CHECK_NOTHROW(set.add(payment("T2", 100)));
}

TEST_CASE("TransactionSet: вказівники в індексах не псуються при рості й переміщенні")
{
    TransactionSet set = makeSetWithAccounts();
    set.add(payment("T0", 0));
    const Transaction* first = set.outgoing("ACC1").front();

    // Достатньо, щоб std::vector кілька разів перевиділив пам'ять; deque цього не робить.
    for (int i = 1; i < 10'000; ++i)
        set.add(payment("T" + std::to_string(i), i));

    CHECK(set.outgoing("ACC1").front() == first);
    CHECK(first->id() == "T0");

    const TransactionSet moved = std::move(set);
    CHECK(moved.outgoing("ACC1").front() == first);
    CHECK(moved.outgoing("ACC1").back()->id() == "T9999");
}

TEST_CASE("TransactionSet: пошук за id і перевірка без додавання")
{
    TransactionSet set = makeSetWithAccounts();
    set.add(payment("T1", 100));

    REQUIRE(set.findTransaction("T1") != nullptr);
    CHECK(set.findTransaction("T1")->timestamp() == 100);
    CHECK(set.findTransaction("T2") == nullptr);

    CHECK_NOTHROW(set.checkCanAdd(payment("T2", 100)));
    CHECK_THROWS_AS(set.checkCanAdd(payment("T1", 200)), ValidationError);
    CHECK_THROWS_AS(set.checkCanAdd(payment("T2", 50)), ValidationError);
    CHECK(set.transactionCount() == 1); // перевірка нічого не додала
}
