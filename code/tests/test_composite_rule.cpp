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
                return makeFinding(transaction, score_, "because I said so");
        }
        return std::nullopt;
    }

private:
    std::vector<std::string> ids_;
    double score_;
    int* seen_;
};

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

TEST_CASE("AllOfRule: only when all agree")
{
    auto rule = std::make_unique<AllOfRule>("AND");
    rule->add(std::make_unique<FixedRule>("A", std::vector<std::string>{"T1", "T2"}, 0.9));
    rule->add(std::make_unique<FixedRule>("B", std::vector<std::string>{"T2", "T3"}, 0.6));

    const Report report = fourPayments().run(std::move(rule));
    REQUIRE(flagged(report) == std::vector<std::string>{"T2"});
    CHECK(report.findings()[0].score == doctest::Approx(0.6));
    CHECK(report.findings()[0].reason == "A: because I said so; B: because I said so");
}

TEST_CASE("AnyOfRule: when at least one fires")
{
    auto rule = std::make_unique<AnyOfRule>("OR");
    rule->add(std::make_unique<FixedRule>("A", std::vector<std::string>{"T1", "T2"}, 0.9));
    rule->add(std::make_unique<FixedRule>("B", std::vector<std::string>{"T2", "T3"}, 0.6));

    const Report report = fourPayments().run(std::move(rule));
    REQUIRE(flagged(report) == std::vector<std::string>{"T1", "T2", "T3"});
    CHECK(report.findings()[2].score == doctest::Approx(0.6));
    CHECK(report.findings()[1].score == doctest::Approx(0.9));
}

TEST_CASE("WeightedRule: weighted vote")
{
    auto rule = std::make_unique<WeightedRule>("Weight", 0.5);
    rule->add(std::make_unique<FixedRule>("A", std::vector<std::string>{"T1", "T2"}, 1.0), 3.0);
    rule->add(std::make_unique<FixedRule>("B", std::vector<std::string>{"T2", "T3"}, 1.0), 1.0);

    const Report report = fourPayments().run(std::move(rule));
    REQUIRE(flagged(report) == std::vector<std::string>{"T1", "T2"});
    CHECK(report.findings()[0].score == doctest::Approx(0.75));
    CHECK(report.findings()[1].score == doctest::Approx(1.0));
}

TEST_CASE("CompositeRule: nested composite rules (tree)")
{
    auto both = std::make_unique<AllOfRule>("A and B");
    both->add(std::make_unique<FixedRule>("A", std::vector<std::string>{"T1", "T2"}, 1.0));
    both->add(std::make_unique<FixedRule>("B", std::vector<std::string>{"T2"}, 1.0));
    auto root = std::make_unique<AnyOfRule>("(A and B) or C");
    root->add(std::move(both));
    root->add(std::make_unique<FixedRule>("C", std::vector<std::string>{"T4"}, 1.0));

    CHECK(flagged(fourPayments().run(std::move(root))) == std::vector<std::string>{"T2", "T4"});
}

TEST_CASE("CompositeRule: all children see every transaction and reset together")
{
    int seenByB = 0;
    auto rule = std::make_unique<AllOfRule>("AND");
    rule->add(std::make_unique<FixedRule>("A", std::vector<std::string>{}, 1.0));
    rule->add(std::make_unique<FixedRule>("B", std::vector<std::string>{}, 1.0, &seenByB));
    fourPayments().run(std::move(rule));
    CHECK(seenByB == 4);

    RuleTestData data;
    data.pay(0, 1).pay(1, 1).pay(2, 1).pay(3, 1);
    auto any = std::make_unique<AnyOfRule>("OR");
    any->add(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60}));
    Analyzer analyzer;
    analyzer.addRule(std::move(any));
    CHECK(analyzer.run(data.set()).findings().size() == 1);
    CHECK(analyzer.run(data.set()).findings().size() == 1);
}

TEST_CASE("CompositeRule: empty and invalid")
{
    CHECK(fourPayments().run(std::make_unique<AllOfRule>("empty")).findings().empty());

    AnyOfRule rule("OR");
    CHECK_THROWS_AS(rule.add(nullptr), ValidationError);
    CHECK_THROWS_AS(rule.add(std::make_unique<FixedRule>("A", std::vector<std::string>{}, 1.0), 0.0), ValidationError);
    CHECK_THROWS_AS(WeightedRule("Weight", 0.0), ValidationError);
    CHECK_THROWS_AS(WeightedRule("Weight", 1.5), ValidationError);
}

TEST_CASE("RuleFactory: rules from settings")
{
    RuleSettings settings;
    CHECK(RuleFactory().create(settings).ruleCount() == 5);

    settings.frequencyEnabled = false;
    settings.combinedEnabled = false;
    CHECK(RuleFactory().create(settings).ruleCount() == 3);

    settings.cycle.maxLength = 2;
    CHECK_THROWS_AS(RuleFactory().create(settings), ValidationError);
}
