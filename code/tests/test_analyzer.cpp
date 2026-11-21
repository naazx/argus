#include <doctest/doctest.h>

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "argus/dataset_loader.h"
#include "argus/errors.h"
#include "argus/frequency_rule.h"
#include "argus/rule_factory.h"
#include "argus/threshold_rule.h"
#include "rule_test_data.h"

using namespace argus;

namespace {

class HistorySpyRule final : public Rule {
public:
    HistorySpyRule()
        : Rule("Spy")
    {
    }

    std::optional<Finding> inspect(const Transaction&, const TransactionHistory& history) override
    {
        seenCounts.push_back(history.transactionCount());
        return std::nullopt;
    }

    std::vector<std::size_t> seenCounts;
};

class RecordingObserver final : public AnalysisObserver {
public:
    void onTransactionAnalyzed(const Transaction& transaction, const std::vector<Finding>& findings) override
    {
        ids.push_back(transaction.id());
        hits += findings.size();
    }

    std::vector<std::string> ids;
    std::size_t hits = 0;
};

} // namespace

TEST_CASE("Analyzer: a rule sees only the past")
{
    RuleTestData data;
    data.pay(1, 10).pay(2, 10).pay(3, 10);

    auto spy = std::make_unique<HistorySpyRule>();
    const HistorySpyRule* spyView = spy.get();
    Analyzer analyzer;
    analyzer.addRule(std::move(spy));
    const Report report = analyzer.run(data.set());

    CHECK(spyView->seenCounts == std::vector<std::size_t>{0, 1, 2});
    CHECK(report.analyzedCount() == 3);
}

TEST_CASE("Analyzer: invalid rules")
{
    Analyzer analyzer;
    CHECK_THROWS_AS(analyzer.addRule(nullptr), ValidationError);

    analyzer.addRule(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60}));
    CHECK_THROWS_AS(analyzer.addRule(std::make_unique<FrequencyRule>(FrequencyLimits{5, 10})), ValidationError);
    CHECK(analyzer.ruleCount() == 1);
}

TEST_CASE("Analyzer: no rules and no data")
{
    Analyzer analyzer;
    const Report empty = analyzer.run(TransactionSet());
    CHECK(empty.findings().empty());
    CHECK(empty.analyzedCount() == 0);

    RuleTestData data;
    data.pay(1, 10);
    CHECK(analyzer.run(data.set()).analyzedCount() == 1);
}

TEST_CASE("Report: hit counts and lookup by transaction")
{
    Report report({"Threshold", "Frequency", "Deviation"});
    report.add({"T1", "Threshold", 0.7, "a"});
    report.add({"T1", "Deviation", 0.9, "b"});
    report.add({"T2", "Threshold", 0.6, "c"});

    CHECK(report.countFor("Threshold") == 2);
    CHECK(report.countFor("Frequency") == 0);
    CHECK(report.countFor("Unknown") == 0);
    CHECK(report.suspiciousCount() == 2);

    const auto forT1 = report.findingsFor("T1");
    REQUIRE(forT1.size() == 2);
    CHECK(forT1[0]->ruleName == "Threshold");
    CHECK(forT1[1]->ruleName == "Deviation");
    CHECK(report.findingsFor("T3").empty());
    CHECK(report.isSuspicious("T2"));
    CHECK_FALSE(report.isSuspicious("T3"));

    CHECK_THROWS_AS(report.add({"T4", "Unknown", 0.5, "d"}), ValidationError);
}

TEST_CASE("Default rules find card testing in the data/ sample")
{
    const std::string dir = ARGUS_DATA_DIR;
    const LoadResult loaded = DatasetLoader().load(dir + "/accounts.csv", dir + "/transactions.csv");
    Analyzer analyzer = RuleFactory().create(RuleSettings());
    const Report report = analyzer.run(loaded.data);

    CHECK(report.analyzedCount() == 18);
    CHECK(report.countFor("Threshold") == 1);
    CHECK(report.countFor("Frequency") == 2);
    CHECK(report.countFor("Deviation") == 1);
    CHECK(report.countFor("Cycle") == 0);
    CHECK(report.countFor("Unusual large amount") == 1);

    CHECK(report.suspiciousCount() == 3);
    CHECK(report.isSuspicious("T0015"));
    CHECK(report.isSuspicious("T0016"));
    CHECK(report.findingsFor("T0017").size() == 3);
}

TEST_CASE("Analyzer: live mode gives the same result as batch mode")
{
    RuleTestData data;
    data.pay(0, 1).pay(1, 1).pay(2, 1).pay(3, 1).pay(100, 1).pay(101, 1);

    Analyzer batch;
    batch.addRule(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60}));
    const Report expected = batch.run(data.set());

    Analyzer live;
    live.addRule(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60}));
    RecordingObserver observer;
    live.subscribe(&observer);
    live.start(data.set());
    std::size_t hits = 0;
    for (const Transaction& transaction : data.set().transactions())
        hits += live.feed(transaction).size();

    CHECK(hits == expected.findings().size());
    CHECK(live.liveReport().findings().size() == expected.findings().size());
    CHECK(live.liveReport().analyzedCount() == 6);
    CHECK(observer.ids.size() == 6);
    CHECK(observer.hits == hits);
}

TEST_CASE("Analyzer: observers in batch mode and unsubscribing")
{
    RuleTestData data;
    data.pay(0, 1).pay(1, 1);
    Analyzer analyzer;
    RecordingObserver first;
    RecordingObserver second;
    analyzer.subscribe(&first);
    analyzer.subscribe(&first);
    analyzer.subscribe(&second);
    analyzer.run(data.set());
    CHECK(first.ids.size() == 2);
    CHECK(second.ids.size() == 2);

    analyzer.unsubscribe(&second);
    analyzer.run(data.set());
    CHECK(first.ids.size() == 4);
    CHECK(second.ids.size() == 2);
    CHECK_THROWS_AS(analyzer.subscribe(nullptr), ValidationError);
}

TEST_CASE("Analyzer: an invalid transaction in live mode changes nothing")
{
    RuleTestData data;
    data.pay(10, 1).pay(20, 1).pay(30, 1);
    const auto& t = data.set().transactions();

    Analyzer analyzer;
    analyzer.addRule(std::make_unique<FrequencyRule>(FrequencyLimits{2, 60}));
    CHECK_THROWS_AS(analyzer.feed(t[0]), ValidationError);
    CHECK_THROWS_AS(analyzer.liveReport(), ValidationError);

    analyzer.start(data.set());
    analyzer.feed(t[1]);
    CHECK_THROWS_AS(analyzer.feed(t[0]), ValidationError);
    CHECK_THROWS_AS(analyzer.feed(t[1]), ValidationError);
    CHECK(analyzer.feed(t[2]).empty());
    CHECK(analyzer.liveReport().analyzedCount() == 2);
}
