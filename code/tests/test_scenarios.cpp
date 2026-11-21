#include <doctest/doctest.h>

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "argus/account_takeover_scenario.h"
#include "argus/card_testing_scenario.h"
#include "argus/cycle_laundering_scenario.h"
#include "argus/default_generator.h"
#include "argus/money_mule_scenario.h"

using namespace argus;

namespace {

std::vector<const Transaction*> inject(const FraudScenario& scenario, GeneratedData& out)
{
    GeneratorContext context(3, 0, 10 * 86'400);
    for (int i = 0; i < 5; ++i)
        context.addAccount("P", "Customer", AccountKind::Personal);
    context.addAccount("B", "Company", AccountKind::Business);
    context.addAccount("S", "Shop", AccountKind::Merchant);
    scenario.inject(context);
    out = context.build();

    std::vector<const Transaction*> result;
    for (const Transaction& transaction : out.data.transactions()) {
        if (out.labels.scenarioOf(transaction.id()) == scenario.name())
            result.push_back(&transaction);
    }
    return result;
}

} // namespace

TEST_CASE("CardTestingScenario: small purchases, then a large one, at one shop")
{
    GeneratedData data;
    const auto fraud = inject(CardTestingScenario(), data);

    REQUIRE(fraud.size() >= 5);
    REQUIRE(fraud.size() <= 7);
    for (std::size_t i = 0; i + 1 < fraud.size(); ++i) {
        CHECK(fraud[i]->amount() <= 5'00);
        CHECK(fraud[i]->to() == fraud.back()->to());
        CHECK(fraud[i]->from() == fraud.back()->from());
    }
    CHECK(fraud.back()->amount() >= 5'000'00);
    CHECK(fraud[3]->timestamp() - fraud[0]->timestamp() < 60);
}

TEST_CASE("AccountTakeoverScenario: a large transfer to a new account")
{
    GeneratedData data;
    const auto fraud = inject(AccountTakeoverScenario(), data);

    REQUIRE(!fraud.empty());
    REQUIRE(fraud.size() <= 2);
    for (const Transaction* transaction : fraud) {
        CHECK(transaction->type() == TransactionType::Transfer);
        CHECK(transaction->to() == "X001");
        CHECK(transaction->amount() >= 15'000'00);
    }
}

TEST_CASE("MoneyMuleScenario: money comes in and quickly goes out")
{
    GeneratedData data;
    const auto fraud = inject(MoneyMuleScenario(), data);

    REQUIRE(fraud.size() >= 5);
    CHECK(fraud.front()->to() == "M001");
    CHECK(fraud.front()->from() == "B001");

    Cents sentOut = 0;
    for (std::size_t i = 1; i < fraud.size(); ++i) {
        CHECK(fraud[i]->from() == "M001");
        sentOut += fraud[i]->amount();
    }
    CHECK(sentOut <= fraud.front()->amount());
    CHECK(fraud.front()->amount() - sentOut < static_cast<Cents>(fraud.size()));
}

TEST_CASE("CycleLaunderingScenario: two laps between new accounts, amounts under the limit")
{
    GeneratedData data;
    const auto fraud = inject(CycleLaunderingScenario(), data);

    REQUIRE(fraud.size() >= 6);
    REQUIRE(fraud.size() % 2 == 0);
    const std::size_t ring = fraud.size() / 2;
    for (std::size_t i = 0; i < fraud.size(); ++i) {
        CHECK(fraud[i]->type() == TransactionType::Transfer);
        CHECK(fraud[i]->amount() < 10'000'00);
        CHECK(fraud[i]->from()[0] == 'L');
        if (i + 1 < fraud.size()) {
            CHECK(fraud[i]->to() == fraud[i + 1]->from());
            CHECK(fraud[i + 1]->amount() < fraud[i]->amount());
        }
    }
    CHECK(fraud[ring - 1]->to() == fraud[0]->from());
}

TEST_CASE("makeDefaultGenerator: all scenarios are present")
{
    const GeneratedData data = makeDefaultGenerator(42).generate();

    std::map<std::string, int> byScenario;
    for (const auto& label : data.labels.all())
        ++byScenario[label.second];

    CHECK(byScenario.size() == 4);
    CHECK(byScenario["cycle_laundering"] >= 3 * 6);
    CHECK(byScenario["card_testing"] >= 4 * 5);
    CHECK(byScenario["account_takeover"] >= 4);
    CHECK(byScenario["money_mule"] >= 3 * 5);
    CHECK(data.data.transactionCount() > 1'000);
}
