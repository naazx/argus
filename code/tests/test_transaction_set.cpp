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
    set.addAccount(Account("ACC1", "Olena", AccountKind::Personal));
    set.addAccount(Account("ACC2", "Petro", AccountKind::Personal));
    set.addAccount(Account("SHOP", "Coffee shop", AccountKind::Merchant));
    return set;
}

Transaction payment(const std::string& id, Timestamp time, const AccountId& from = "ACC1")
{
    return Transaction(id, time, from, "SHOP", 100, TransactionType::Payment);
}

} // namespace

TEST_CASE("TransactionSet: outgoing and incoming indexes")
{
    TransactionSet set = makeSetWithAccounts();
    set.add(payment("T1", 10));
    set.add(Transaction("T2", 20, "ACC2", "ACC1", 500, TransactionType::Transfer));
    set.add(payment("T3", 30));

    CHECK(set.transactionCount() == 3);

    const auto& out = set.outgoing("ACC1");
    REQUIRE(out.size() == 2);
    CHECK(out[0]->id() == "T1");
    CHECK(out[1]->id() == "T3");

    const auto& in = set.incoming("ACC1");
    REQUIRE(in.size() == 1);
    CHECK(in[0]->id() == "T2");

    CHECK(set.incoming("SHOP").size() == 2);
}

TEST_CASE("TransactionSet: account without transactions and unknown account")
{
    const TransactionSet set = makeSetWithAccounts();
    CHECK(set.outgoing("ACC2").empty());
    CHECK(set.outgoing("NOPE").empty());
    CHECK(set.findAccount("ACC1") != nullptr);
    CHECK(set.findAccount("NOPE") == nullptr);
}

TEST_CASE("TransactionSet: rejects invalid transactions")
{
    TransactionSet set = makeSetWithAccounts();
    set.add(payment("T1", 100));

    SUBCASE("duplicate id") { CHECK_THROWS_AS(set.add(payment("T1", 200)), ValidationError); }
    SUBCASE("unknown account") { CHECK_THROWS_AS(set.add(payment("T2", 200, "GHOST")), ValidationError); }
    SUBCASE("time earlier than the previous transaction") { CHECK_THROWS_AS(set.add(payment("T2", 99)), ValidationError); }
    SUBCASE("duplicate account")
    {
        CHECK_THROWS_AS(set.addAccount(Account("ACC1", "Twin", AccountKind::Personal)), ValidationError);
    }

    CHECK(set.transactionCount() == 1);
    CHECK(set.outgoing("ACC1").size() == 1);
}

TEST_CASE("TransactionSet: equal times are allowed")
{
    TransactionSet set = makeSetWithAccounts();
    set.add(payment("T1", 100));
    CHECK_NOTHROW(set.add(payment("T2", 100)));
}

TEST_CASE("TransactionSet: index pointers survive growth and moves")
{
    TransactionSet set = makeSetWithAccounts();
    set.add(payment("T0", 0));
    const Transaction* first = set.outgoing("ACC1").front();

    for (int i = 1; i < 10'000; ++i)
        set.add(payment("T" + std::to_string(i), i));

    CHECK(set.outgoing("ACC1").front() == first);
    CHECK(first->id() == "T0");

    const TransactionSet moved = std::move(set);
    CHECK(moved.outgoing("ACC1").front() == first);
    CHECK(moved.outgoing("ACC1").back()->id() == "T9999");
}

TEST_CASE("TransactionSet: lookup by id and checking without adding")
{
    TransactionSet set = makeSetWithAccounts();
    set.add(payment("T1", 100));

    REQUIRE(set.findTransaction("T1") != nullptr);
    CHECK(set.findTransaction("T1")->timestamp() == 100);
    CHECK(set.findTransaction("T2") == nullptr);

    CHECK_NOTHROW(set.checkCanAdd(payment("T2", 100)));
    CHECK_THROWS_AS(set.checkCanAdd(payment("T1", 200)), ValidationError);
    CHECK_THROWS_AS(set.checkCanAdd(payment("T2", 50)), ValidationError);
    CHECK(set.transactionCount() == 1);
}
