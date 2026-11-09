#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "argus/composite_rule.h"
#include "argus/errors.h"
#include "argus/frequency_rule.h"
#include "argus/rule_factory.h"
#include "rule_test_data.h"

using namespace argus;

namespace {

// Правило з заздалегідь відомими відповідями: спрацьовує на транзакціях зі списку з даною
// підозрою і рахує, скільки транзакцій побачило.
class FixedRule final : public Rule {
public:
    FixedRule(std::string name, std::vector<std::string> ids, double score, int* seen = nullptr)
        : Rule(std::move(name))
        , ids_(std::move(ids))
        , score_(score)
        , seen_(seen)
    {
    }

    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory&) override
    {
        if (seen_ != nullptr)
            ++*seen_;
        for (const auto& id : ids_) {
            if (id == transaction.id())
                return makeFinding(transaction, score_, "так сказано");
        }
        return std::nullopt;
    }

private:
    std::vector<std::string> ids_;
    double score_;
    int* seen_;
};

// Транзакції T1…T4.
RuleTestData fourPayments()
{
    RuleTestData data;
    data.pay(0, 10).pay(100, 10).pay(200, 10).pay(300, 10);
    return data;
}

std::vector<std::string> flagged(const Report& report)
{
    std::vector<std::string> ids;
    for (const auto& finding : report.findings())
        ids.push_back(finding.transactionId);
    return ids;
}

} // namespace

TEST_CASE("AllOfRule: лише коли згодні всі")
{
    auto rule = std::make_unique<AllOfRule>("І");
    rule->add(std::make_unique<FixedRule>("A", std::vector<std::string>{"T1", "T2"}, 0.9));
    rule->add(std::make_unique<FixedRule>("B", std::vector<std::string>{"T2", "T3"}, 0.6));

    const Report report = fourPayments().run(std::move(rule));
    REQUIRE(flagged(report) == std::vector<std::string>{"T2"});
    CHECK(report.findings()[0].score == doctest::Approx(0.6)); // найменша з підозр
    CHECK(report.findings()[0].reason == "A: так сказано; B: так сказано");
}

TEST_CASE("AnyOfRule: коли спрацювало хоча б одне")
{
    auto rule = std::make_unique<AnyOfRule>("АБО");
    rule->add(std::make_unique<FixedRule>("A", std::vector<std::string>{"T1", "T2"}, 0.9));
    rule->add(std::make_unique<FixedRule>("B", std::vector<std::string>{"T2", "T3"}, 0.6));

    const Report report = fourPayments().run(std::move(rule));
    REQUIRE(flagged(report) == std::vector<std::string>{"T1", "T2", "T3"});
    CHECK(report.findings()[2].score == doctest::Approx(0.6));
    CHECK(report.findings()[1].score == doctest::Approx(0.9)); // найбільша з підозр
}

TEST_CASE("WeightedRule: зважене голосування")
{
    // Ваги 3 і 1. T1: лише A → 3·1.0/4 = 0.75; T3: лише B → 1·1.0/4 = 0.25; T2: обидва → 1.0.
    auto rule = std::make_unique<WeightedRule>("Вага", 0.5);
    rule->add(std::make_unique<FixedRule>("A", std::vector<std::string>{"T1", "T2"}, 1.0), 3.0);
    rule->add(std::make_unique<FixedRule>("B", std::vector<std::string>{"T2", "T3"}, 1.0), 1.0);

    const Report report = fourPayments().run(std::move(rule));
    REQUIRE(flagged(report) == std::vector<std::string>{"T1", "T2"});
    CHECK(report.findings()[0].score == doctest::Approx(0.75));
    CHECK(report.findings()[1].score == doctest::Approx(1.0));
}

TEST_CASE("CompositeRule: вкладені складені правила (дерево)")
{
    // (A І B) АБО C — Composite може містити інші Composite.
    auto both = std::make_unique<AllOfRule>("A і B");
    both->add(std::make_unique<FixedRule>("A", std::vector<std::string>{"T1", "T2"}, 1.0));
    both->add(std::make_unique<FixedRule>("B", std::vector<std::string>{"T2"}, 1.0));
    auto root = std::make_unique<AnyOfRule>("(A і B) або C");
    root->add(std::move(both));
    root->add(std::make_unique<FixedRule>("C", std::vector<std::string>{"T4"}, 1.0));

    CHECK(flagged(fourPayments().run(std::move(root))) == std::vector<std::string>{"T2", "T4"});
}

TEST_CASE("CompositeRule: усі діти бачать кожну транзакцію і скидаються разом")
{
    int seenByB = 0;
    auto rule = std::make_unique<AllOfRule>("І");
    rule->add(std::make_unique<FixedRule>("A", std::vector<std::string>{}, 1.0)); // ніколи не спрацьовує
    rule->add(std::make_unique<FixedRule>("B", std::vector<std::string>{}, 1.0, &seenByB));
    fourPayments().run(std::move(rule));
    CHECK(seenByB == 4); // хоч A вже сказало «ні», B однаково побачило все

    // Частота всередині складеного правила після reset починає з нуля, як і окрема.
    RuleTestData data;
    data.pay(0, 1).pay(1, 1).pay(2, 1).pay(3, 1);
    auto any = std::make_unique<AnyOfRule>("АБО");
    any->add(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60}));
    Analyzer analyzer;
    analyzer.addRule(std::move(any));
    CHECK(analyzer.run(data.set()).findings().size() == 1);
    CHECK(analyzer.run(data.set()).findings().size() == 1);
}

TEST_CASE("CompositeRule: порожнє і некоректне")
{
    CHECK(fourPayments().run(std::make_unique<AllOfRule>("порожнє")).findings().empty());

    AnyOfRule rule("АБО");
    CHECK_THROWS_AS(rule.add(nullptr), ValidationError);
    CHECK_THROWS_AS(rule.add(std::make_unique<FixedRule>("A", std::vector<std::string>{}, 1.0), 0.0), ValidationError);
    CHECK_THROWS_AS(WeightedRule("Вага", 0.0), ValidationError);
    CHECK_THROWS_AS(WeightedRule("Вага", 1.5), ValidationError);
}

TEST_CASE("RuleFactory: правила за налаштуваннями")
{
    RuleSettings settings;
    CHECK(RuleFactory().create(settings).ruleCount() == 5);

    settings.frequencyEnabled = false;
    settings.combinedEnabled = false;
    CHECK(RuleFactory().create(settings).ruleCount() == 3);

    settings.cycle.maxLength = 2; // некоректно: перевіряє конструктор CycleRule
    CHECK_THROWS_AS(RuleFactory().create(settings), ValidationError);
}
