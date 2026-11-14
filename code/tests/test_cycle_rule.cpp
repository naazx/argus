#include <doctest/doctest.h>

#include <memory>
#include <string>
#include <vector>

#include "argus/analyzer.h"
#include "argus/cycle_rule.h"
#include "argus/errors.h"

using namespace argus;

namespace {

class TransferData {
public:
    TransferData()
    {
        for (const char* id : {"A", "B", "C", "D", "E", "F"})
            set_.addAccount(Account(id, id, AccountKind::Personal));
        set_.addAccount(Account("SHOP", "Магазин", AccountKind::Merchant));
    }

    TransferData& transfer(int minute, const AccountId& from, const AccountId& to)
    {
        set_.add(Transaction("T" + std::to_string(next_++), minute * 60, from, to, 1'000'00, TransactionType::Transfer));
        return *this;
    }

    TransferData& payment(int minute, const AccountId& from)
    {
        set_.add(Transaction("T" + std::to_string(next_++), minute * 60, from, "SHOP", 1'000'00, TransactionType::Payment));
        return *this;
    }

    std::vector<std::string> run(CycleLimits limits) const
    {
        const Report result = report(limits);
        std::vector<std::string> ids;
        for (const Finding& finding : result.findings())
            ids.push_back(finding.transactionId);
        return ids;
    }

    Report report(CycleLimits limits) const
    {
        Analyzer analyzer;
        analyzer.addRule(std::make_unique<CycleRule>(limits));
        return analyzer.run(set_);
    }

private:
    TransactionSet set_;
    int next_ = 1;
};

const CycleLimits kLimits{5, 60 * 60};

} // namespace

TEST_CASE("CycleRule: коло з трьох рахунків")
{
    TransferData data;
    data.transfer(0, "A", "B").transfer(10, "B", "C").transfer(20, "C", "A");

    const Report report = data.report(kLimits);
    REQUIRE(report.findings().size() == 1);
    CHECK(report.findings()[0].transactionId == "T3");
    CHECK(report.findings()[0].reason == "гроші пройшли по колу C → A → B → C за 20 хв");
}

TEST_CASE("CycleRule: що не є циклом")
{
    SUBCASE("повернення боргу між двома рахунками")
    {
        TransferData data;
        data.transfer(0, "A", "B").transfer(5, "B", "A");
        CHECK(data.run(kLimits).empty());
    }
    SUBCASE("час іде назад: гроші не могли піти далі раніше, ніж прийшли")
    {
        TransferData data;
        data.transfer(0, "B", "C").transfer(10, "A", "B").transfer(20, "C", "A");
        CHECK(data.run(kLimits).empty());
    }
    SUBCASE("коло довше за вікно")
    {
        TransferData data;
        data.transfer(0, "A", "B").transfer(40, "B", "C").transfer(70, "C", "A");
        CHECK(data.run(kLimits).empty());
    }
    SUBCASE("оплата в магазин — не переказ")
    {
        TransferData data;
        data.transfer(0, "A", "B").payment(5, "B").transfer(10, "B", "C").transfer(20, "C", "A");
        CHECK(data.run(kLimits) == std::vector<std::string>{"T4"});
    }
}

TEST_CASE("CycleRule: обмеження довжини")
{
    TransferData data;
    data.transfer(0, "A", "B").transfer(1, "B", "C").transfer(2, "C", "D").transfer(3, "D", "E").transfer(4, "E", "A");

    CHECK(data.run(CycleLimits{5, 3'600}) == std::vector<std::string>{"T5"});
    CHECK(data.run(CycleLimits{4, 3'600}).empty());
}

TEST_CASE("CycleRule: пошук обходить тупики (backtracking)")
{
    TransferData data;
    data.transfer(0, "A", "B")
        .transfer(1, "B", "D")
        .transfer(2, "D", "E")
        .transfer(3, "B", "C")
        .transfer(4, "C", "A");
    CHECK(data.run(kLimits) == std::vector<std::string>{"T5"});
}

TEST_CASE("CycleRule: друге коло ловиться на кожному переказі")
{
    TransferData data;
    data.transfer(0, "A", "B").transfer(10, "B", "C").transfer(20, "C", "A")
        .transfer(30, "A", "B").transfer(40, "B", "C").transfer(50, "C", "A");
    CHECK(data.run(kLimits) == std::vector<std::string>{"T3", "T4", "T5", "T6"});
}

TEST_CASE("CycleRule: некоректні параметри")
{
    CHECK_THROWS_AS(CycleRule(CycleLimits{2, 3'600}), ValidationError);
    CHECK_THROWS_AS(CycleRule(CycleLimits{5, 0}), ValidationError);
}
