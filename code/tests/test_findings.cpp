#include <memory>

#include <doctest/doctest.h>

#include "argus/composite_rule.h"
#include "argus/deviation_rule.h"
#include "argus/threshold_rule.h"
#include "rule_test_data.h"

using namespace argus;

TEST_CASE("Finding: reason code and arguments")
{
    RuleTestData data;
    data.pay(1, 3'000);

    const Report report = data.run(std::make_unique<ThresholdRule>(ThresholdLimits{1'000 * 100, 1'000 * 100, 1'000 * 100}));

    REQUIRE(report.findings().size() == 1);
    const Finding& finding = report.findings()[0];
    CHECK(finding.code == ReasonCode::Threshold);
    CHECK(finding.args == std::vector<std::string>{"3000.00", "1000.00", "personal"});
    CHECK(finding.reason == describe(finding.code, finding.args, finding.parts));
}

TEST_CASE("describe: templates, composite parts and custom text")
{
    CHECK(describe(ReasonCode::Cycle, {"A → B → A", "15"}, {}) == "money went around the cycle A → B → A in 15 min");
    CHECK(describe(ReasonCode::Custom, {"free text"}, {}) == "free text");

    Finding a{"T1", "A", 0.5, "first"};
    Finding b{"T1", "B", 0.5, "second"};
    CHECK(describe(ReasonCode::AllOf, {}, {a, b}) == "A: first; B: second");
    CHECK(describe(ReasonCode::Weighted, {"0.75", "0.50"}, {a}) == "weighted score 0.75 (threshold 0.50): A: first");
}

TEST_CASE("Composite finding keeps what its children found")
{
    RuleTestData data;
    data.pay(1, 100).pay(2, 120).pay(3, 80).pay(4, 130).pay(5, 5'000);

    auto rule = std::make_unique<AllOfRule>("Big and unusual");
    rule->add(std::make_unique<DeviationRule>(DeviationLimits{3.0, 3}));
    rule->add(std::make_unique<ThresholdRule>(ThresholdLimits{1'000 * 100, 1'000 * 100, 1'000 * 100}));
    const Report report = data.run(std::move(rule));

    REQUIRE(report.findings().size() == 1);
    const Finding& finding = report.findings()[0];
    CHECK(finding.code == ReasonCode::AllOf);
    REQUIRE(finding.parts.size() == 2);
    CHECK(finding.parts[0].code == ReasonCode::Deviation);
    CHECK(finding.parts[1].code == ReasonCode::Threshold);
    CHECK(finding.reason == "Deviation: " + finding.parts[0].reason + "; Threshold: " + finding.parts[1].reason);
}

TEST_CASE("DeviationRule: statistics per transaction type")
{
    RuleTestData data;
    data.pay(1, 100).pay(2, 120).pay(3, 80).pay(4, 130).transfer(5, 5'000);

    SUBCASE("per type: a transfer is not compared with purchases")
    {
        CHECK(data.run(std::make_unique<DeviationRule>(DeviationLimits{3.0, 3, true})).findings().empty());
    }
    SUBCASE("one statistic for everything: the transfer looks unusual")
    {
        const Report report = data.run(std::make_unique<DeviationRule>(DeviationLimits{3.0, 3, false}));
        REQUIRE(report.findings().size() == 1);
        CHECK(report.findings()[0].args[3] == "transaction");
    }
}
