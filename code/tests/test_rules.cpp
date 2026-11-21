#include <doctest/doctest.h>

#include <memory>
#include <random>
#include <string>
#include <vector>

#include "argus/deviation_rule.h"
#include "argus/errors.h"
#include "argus/frequency_rule.h"
#include "argus/naive_frequency_rule.h"
#include "argus/threshold_rule.h"
#include "rule_test_data.h"

using namespace argus;

namespace {

std::unique_ptr<ThresholdRule> threshold()
{
    return std::make_unique<ThresholdRule>(ThresholdLimits{1'000 * 100, 50'000 * 100, 50'000 * 100});
}

std::vector<std::string> flaggedIds(const Report& report)
{
    std::vector<std::string> ids;
    for (const auto& finding : report.findings())
        ids.push_back(finding.transactionId);
    return ids;
}

} // namespace

TEST_CASE("ThresholdRule: the limit depends on the account kind")
{
    RuleTestData data;
    data.pay(1, 999).pay(2, 1'000).pay(3, 1'001).pay(4, 3'000).pay(5, 20'000, "BIZ1");

    const Report report = data.run(threshold());

    CHECK(flaggedIds(report) == std::vector<std::string>{"T3", "T4"});
    CHECK(report.findings()[0].score == doctest::Approx(0.5005));
    CHECK(report.findings()[1].score == doctest::Approx(1.0));
    CHECK(report.findings()[1].reason == "amount 3000.00 exceeds the limit 1000.00 for a personal account");
}

TEST_CASE("ThresholdRule: deposits are not checked, invalid limits are rejected")
{
    RuleTestData data;
    data.deposit(1, 1'000'000);
    CHECK(data.run(threshold()).findings().empty());

    CHECK_THROWS_AS(ThresholdRule(ThresholdLimits{0, 1, 1}), ValidationError);
    CHECK_THROWS_AS(ThresholdRule(ThresholdLimits{1, 1, -5}), ValidationError);
}

TEST_CASE("FrequencyRule: sliding window")
{
    RuleTestData data;
    data.pay(0, 1).pay(10, 1).pay(20, 1)
        .pay(30, 1)
        .pay(60, 1)
        .pay(200, 1);

    const Report report = data.run(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60}));

    CHECK(flaggedIds(report) == std::vector<std::string>{"T4", "T5"});
    CHECK(report.findings()[0].reason == "4 transactions in 60 s, allowed at most 3");
}

TEST_CASE("FrequencyRule: accounts are counted separately")
{
    RuleTestData data;
    data.pay(0, 1).pay(1, 1, "BIZ1").pay(2, 1).pay(3, 1, "BIZ1").pay(4, 1).pay(5, 1, "BIZ1");
    CHECK(data.run(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60})).findings().empty());
}

TEST_CASE("FrequencyRule: invalid parameters")
{
    CHECK_THROWS_AS(FrequencyRule(FrequencyLimits{0, 60}), ValidationError);
    CHECK_THROWS_AS(FrequencyRule(FrequencyLimits{3, 0}), ValidationError);
    CHECK_THROWS_AS(NaiveFrequencyRule(FrequencyLimits{3, -1}), ValidationError);
}

TEST_CASE("FrequencyRule and NaiveFrequencyRule give the same result")
{
    std::mt19937 random(42);
    std::uniform_int_distribution<int> gap(0, 40);
    std::uniform_int_distribution<int> who(0, 1);

    RuleTestData data;
    Timestamp time = 0;
    for (int i = 0; i < 3'000; ++i) {
        time += gap(random);
        data.pay(time, 10, who(random) == 0 ? "ACC1" : "BIZ1");
    }

    const FrequencyLimits limits{4, 90};
    const Report fast = data.run(std::make_unique<FrequencyRule>(limits));
    const Report naive = data.run(std::make_unique<NaiveFrequencyRule>(limits));

    REQUIRE(!fast.findings().empty());
    REQUIRE(fast.findings().size() == naive.findings().size());
    for (std::size_t i = 0; i < fast.findings().size(); ++i) {
        CHECK(fast.findings()[i].transactionId == naive.findings()[i].transactionId);
        CHECK(fast.findings()[i].reason == naive.findings()[i].reason);
    }
}

TEST_CASE("DeviationRule: unusually large amount")
{
    RuleTestData data;
    data.pay(1, 100).pay(2, 120).pay(3, 80)
        .pay(4, 130)
        .pay(5, 5'000);

    const Report report = data.run(std::make_unique<DeviationRule>(DeviationLimits{3.0, 3}));

    REQUIRE(flaggedIds(report) == std::vector<std::string>{"T5"});
    CHECK(report.findings()[0].score == doctest::Approx(1.0));
}

TEST_CASE("DeviationRule: edge cases")
{
    const DeviationLimits limits{3.0, 3};

    SUBCASE("too little history")
    {
        RuleTestData data;
        data.pay(1, 100).pay(2, 100).pay(3, 1'000'000);
        CHECK(data.run(std::make_unique<DeviationRule>(limits)).findings().empty());
    }
    SUBCASE("equal amounts: deviation is 0 and cannot be divided by")
    {
        RuleTestData data;
        data.pay(1, 100).pay(2, 100).pay(3, 100).pay(4, 1'000'000);
        CHECK(data.run(std::make_unique<DeviationRule>(limits)).findings().empty());
    }
    SUBCASE("a small amount is not suspicious")
    {
        RuleTestData data;
        data.pay(1, 100).pay(2, 120).pay(3, 80).pay(4, 1);
        CHECK(data.run(std::make_unique<DeviationRule>(limits)).findings().empty());
    }
    SUBCASE("invalid parameters")
    {
        CHECK_THROWS_AS(DeviationRule(DeviationLimits{0.0, 3}), ValidationError);
        CHECK_THROWS_AS(DeviationRule(DeviationLimits{3.0, 1}), ValidationError);
    }
}

TEST_CASE("Rule: a repeated analysis does not depend on the previous one")
{
    RuleTestData data;
    data.pay(0, 1).pay(1, 1).pay(2, 1).pay(3, 1);

    Analyzer analyzer;
    analyzer.addRule(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60}));
    const Report first = analyzer.run(data.set());
    const Report second = analyzer.run(data.set());

    CHECK(first.findings().size() == 1);
    CHECK(second.findings().size() == 1);
}
