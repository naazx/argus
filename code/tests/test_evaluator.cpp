#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "argus/default_generator.h"
#include "argus/evaluator.h"
#include "argus/rule_factory.h"

using namespace argus;

TEST_CASE("Evaluator: precision, recall and F1 on known numbers")
{
    Labels labels;
    for (const char* id : {"T1", "T2", "T3", "T4"})
        labels.add(id, "fraud");

    Report report({"A", "B"});
    report.add({"T1", "A", 1.0, ""});
    report.add({"T2", "A", 1.0, ""});
    report.add({"T9", "A", 1.0, ""});
    report.add({"T2", "B", 1.0, ""});
    report.add({"T3", "B", 1.0, ""});

    const std::vector<RuleQuality> result = Evaluator().evaluate(report, labels);
    REQUIRE(result.size() == 3);

    const RuleQuality& a = result[0];
    CHECK(a.ruleName == "A");
    CHECK(a.truePositives == 2);
    CHECK(a.falsePositives == 1);
    CHECK(a.falseNegatives == 2);
    CHECK(a.precision() == doctest::Approx(2.0 / 3.0));
    CHECK(a.recall() == doctest::Approx(0.5));
    CHECK(a.f1() == doctest::Approx(2.0 * (2.0 / 3.0) * 0.5 / (2.0 / 3.0 + 0.5)));

    const RuleQuality& all = result[2];
    CHECK(all.ruleName == Evaluator::kAllRules);
    CHECK(all.truePositives == 3);
    CHECK(all.falsePositives == 1);
    CHECK(all.falseNegatives == 1);
}

TEST_CASE("Evaluator: no hits and no fraud means no division by zero")
{
    const RuleQuality empty;
    CHECK(empty.precision() == 0.0);
    CHECK(empty.recall() == 0.0);
    CHECK(empty.f1() == 0.0);

    Report report({"A"});
    report.add({"T1", "A", 1.0, ""});
    const auto result = Evaluator().evaluate(report, Labels());
    CHECK(result[0].falsePositives == 1);
    CHECK(result[0].recall() == 0.0);
}

TEST_CASE("Evaluator: scenario coverage")
{
    Labels labels;
    labels.add("T1", "card_testing");
    labels.add("T2", "card_testing");
    labels.add("T3", "account_takeover");

    Report report({"A"});
    report.add({"T2", "A", 1.0, ""});

    const auto coverage = Evaluator().coverage(report, labels);
    REQUIRE(coverage.size() == 2);
    CHECK(coverage[0].scenario == "account_takeover");
    CHECK(coverage[0].caught == 0);
    CHECK(coverage[1].total == 2);
    CHECK(coverage[1].caught == 1);
}

TEST_CASE("Default rules on generated data")
{
    const GeneratedData generated = makeDefaultGenerator(42).generate();
    Analyzer analyzer = RuleFactory().create(RuleSettings());
    const Report report = analyzer.run(generated.data);
    const Evaluator evaluator;
    const auto quality = evaluator.evaluate(report, generated.labels);

    REQUIRE(quality.size() == 6);
    CHECK(quality[0].precision() == 1.0);
    CHECK(quality[1].precision() == 1.0);
    CHECK(quality[3].precision() == 1.0);
    CHECK(quality.back().recall() >= 0.5);

    const RuleQuality& deviation = quality[2];
    const RuleQuality& combined = quality[4];
    CHECK(combined.truePositives == deviation.truePositives);
    CHECK(combined.precision() > 0.8);
    // the composite adds a condition to deviation, so it can only drop false alarms
    CHECK(combined.falsePositives <= deviation.falsePositives);

    // statistics per transaction type: transfers and withdrawals are no longer compared with purchases
    RuleSettings oneStatistic;
    oneStatistic.deviation.perType = false;
    const auto before = evaluator.evaluate(RuleFactory().create(oneStatistic).run(generated.data), generated.labels);
    CHECK(deviation.falsePositives < before[2].falsePositives);

    for (const ScenarioCoverage& scenario : evaluator.coverage(report, generated.labels)) {
        CAPTURE(scenario.scenario);
        CHECK(scenario.caught > 0);
        if (scenario.scenario == "account_takeover")
            CHECK(scenario.caught == scenario.total);
    }
}
