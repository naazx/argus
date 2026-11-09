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

TEST_CASE("ThresholdRule: ліміт залежить від типу рахунку")
{
    RuleTestData data;
    data.pay(1, 999).pay(2, 1'000).pay(3, 1'001).pay(4, 3'000).pay(5, 20'000, "BIZ1");

    const Report report = data.run(threshold());

    // Рівно на ліміті — ще нормально; 20 000 для бізнесу теж.
    CHECK(flaggedIds(report) == std::vector<std::string>{"T3", "T4"});
    CHECK(report.findings()[0].score == doctest::Approx(0.5005));
    CHECK(report.findings()[1].score == doctest::Approx(1.0)); // утричі більше — обрізано до 1
    CHECK(report.findings()[1].reason == "сума 3000.00 перевищує ліміт 1000.00 для рахунку personal");
}

TEST_CASE("ThresholdRule: поповнення не перевіряються, некоректні ліміти відхиляються")
{
    RuleTestData data;
    data.deposit(1, 1'000'000);
    CHECK(data.run(threshold()).findings().empty());

    CHECK_THROWS_AS(ThresholdRule(ThresholdLimits{0, 1, 1}), ValidationError);
    CHECK_THROWS_AS(ThresholdRule(ThresholdLimits{1, 1, -5}), ValidationError);
}

TEST_CASE("FrequencyRule: ковзне вікно")
{
    RuleTestData data;
    // Вікно 60 с, не більше 3 операцій.
    data.pay(0, 1).pay(10, 1).pay(20, 1) // 3 за 20 с — ще нормально
        .pay(30, 1)                      // 4-та у вікні → спрацювання
        .pay(60, 1)                      // операція з 0 с вибула (60 − 0 = 60, не менше за 60): 10, 20, 30, 60 → 4
        .pay(200, 1);                    // далеко від інших → 1

    const Report report = data.run(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60}));

    CHECK(flaggedIds(report) == std::vector<std::string>{"T4", "T5"});
    CHECK(report.findings()[0].reason == "операцій за 60 с: 4, допустимо не більше 3");
}

TEST_CASE("FrequencyRule: рахунки рахуються окремо")
{
    RuleTestData data;
    data.pay(0, 1).pay(1, 1, "BIZ1").pay(2, 1).pay(3, 1, "BIZ1").pay(4, 1).pay(5, 1, "BIZ1");
    // У кожного рахунку по 3 операції — жодного спрацювання, хоч разом їх 6.
    CHECK(data.run(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60})).findings().empty());
}

TEST_CASE("FrequencyRule: некоректні параметри")
{
    CHECK_THROWS_AS(FrequencyRule(FrequencyLimits{0, 60}), ValidationError);
    CHECK_THROWS_AS(FrequencyRule(FrequencyLimits{3, 0}), ValidationError);
    CHECK_THROWS_AS(NaiveFrequencyRule(FrequencyLimits{3, -1}), ValidationError);
}

TEST_CASE("FrequencyRule і NaiveFrequencyRule дають однаковий результат")
{
    // Випадкові, але відтворювані дані: фіксоване зерно генератора.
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

    REQUIRE(!fast.findings().empty()); // інакше тест нічого не перевіряє
    REQUIRE(fast.findings().size() == naive.findings().size());
    for (std::size_t i = 0; i < fast.findings().size(); ++i) {
        CHECK(fast.findings()[i].transactionId == naive.findings()[i].transactionId);
        CHECK(fast.findings()[i].reason == naive.findings()[i].reason);
    }
}

TEST_CASE("DeviationRule: незвично велика сума")
{
    RuleTestData data;
    data.pay(1, 100).pay(2, 120).pay(3, 80) // звичне: середнє 100, відхилення ≈ 16.3
        .pay(4, 130)                        // z ≈ 1.8 — нормально
        .pay(5, 5'000);                     // z у сотні разів більше за поріг

    const Report report = data.run(std::make_unique<DeviationRule>(DeviationLimits{3.0, 3}));

    REQUIRE(flaggedIds(report) == std::vector<std::string>{"T5"});
    CHECK(report.findings()[0].score == doctest::Approx(1.0));
}

TEST_CASE("DeviationRule: граничні випадки")
{
    const DeviationLimits limits{3.0, 3};

    SUBCASE("замало історії")
    {
        RuleTestData data;
        data.pay(1, 100).pay(2, 100).pay(3, 1'000'000); // лише 2 попередні операції
        CHECK(data.run(std::make_unique<DeviationRule>(limits)).findings().empty());
    }
    SUBCASE("однакові суми: відхилення 0, ділити на нього не можна")
    {
        RuleTestData data;
        data.pay(1, 100).pay(2, 100).pay(3, 100).pay(4, 1'000'000);
        CHECK(data.run(std::make_unique<DeviationRule>(limits)).findings().empty());
    }
    SUBCASE("дрібна сума — не підозріла")
    {
        RuleTestData data;
        data.pay(1, 100).pay(2, 120).pay(3, 80).pay(4, 1);
        CHECK(data.run(std::make_unique<DeviationRule>(limits)).findings().empty());
    }
    SUBCASE("некоректні параметри")
    {
        CHECK_THROWS_AS(DeviationRule(DeviationLimits{0.0, 3}), ValidationError);
        CHECK_THROWS_AS(DeviationRule(DeviationLimits{3.0, 1}), ValidationError);
    }
}

TEST_CASE("Rule: повторний аналіз не залежить від попереднього")
{
    RuleTestData data;
    data.pay(0, 1).pay(1, 1).pay(2, 1).pay(3, 1);

    Analyzer analyzer;
    analyzer.addRule(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60}));
    const Report first = analyzer.run(data.set());
    const Report second = analyzer.run(data.set()); // без reset() вікно вже містило б 4 операції

    CHECK(first.findings().size() == 1);
    CHECK(second.findings().size() == 1);
}
