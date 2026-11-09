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

// Правило-шпигун: запам'ятовує, скільки операцій було в історії на кожному виклику.
class HistorySpyRule final : public Rule {
public:
    HistorySpyRule()
        : Rule("Шпигун")
    {
    }

    std::optional<Finding> inspect(const Transaction&, const TransactionHistory& history) override
    {
        seenCounts.push_back(history.transactionCount());
        return std::nullopt;
    }

    std::vector<std::size_t> seenCounts;
};

// Спостерігач для тестів: записує, про які транзакції і скільки спрацювань йому повідомили.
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

TEST_CASE("Analyzer: правило бачить лише минуле")
{
    RuleTestData data;
    data.pay(1, 10).pay(2, 10).pay(3, 10);

    auto spy = std::make_unique<HistorySpyRule>();
    const HistorySpyRule* spyView = spy.get(); // дивимось, але володіє Analyzer
    Analyzer analyzer;
    analyzer.addRule(std::move(spy));
    const Report report = analyzer.run(data.set());

    CHECK(spyView->seenCounts == std::vector<std::size_t>{0, 1, 2});
    CHECK(report.analyzedCount() == 3);
}

TEST_CASE("Analyzer: некоректні правила")
{
    Analyzer analyzer;
    CHECK_THROWS_AS(analyzer.addRule(nullptr), ValidationError);

    analyzer.addRule(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60}));
    CHECK_THROWS_AS(analyzer.addRule(std::make_unique<FrequencyRule>(FrequencyLimits{5, 10})), ValidationError);
    CHECK(analyzer.ruleCount() == 1);
}

TEST_CASE("Analyzer: без правил і без даних")
{
    Analyzer analyzer;
    const Report empty = analyzer.run(TransactionSet());
    CHECK(empty.findings().empty());
    CHECK(empty.analyzedCount() == 0);

    RuleTestData data;
    data.pay(1, 10);
    CHECK(analyzer.run(data.set()).analyzedCount() == 1);
}

TEST_CASE("Report: статистика спрацювань і пошук за транзакцією")
{
    Report report({"Поріг", "Частота", "Відхилення"});
    report.add({"T1", "Поріг", 0.7, "a"});
    report.add({"T1", "Відхилення", 0.9, "b"});
    report.add({"T2", "Поріг", 0.6, "c"});

    CHECK(report.countFor("Поріг") == 2);
    CHECK(report.countFor("Частота") == 0); // не спрацювало, але є в статистиці
    CHECK(report.countFor("Невідоме") == 0);
    CHECK(report.suspiciousCount() == 2);

    const auto forT1 = report.findingsFor("T1");
    REQUIRE(forT1.size() == 2);
    CHECK(forT1[0]->ruleName == "Поріг");
    CHECK(forT1[1]->ruleName == "Відхилення");
    CHECK(report.findingsFor("T3").empty());
    CHECK(report.isSuspicious("T2"));
    CHECK_FALSE(report.isSuspicious("T3"));

    CHECK_THROWS_AS(report.add({"T4", "Невідоме", 0.5, "d"}), ValidationError);
}

TEST_CASE("Стандартні правила на прикладі з data/ знаходять card testing")
{
    const std::string dir = ARGUS_DATA_DIR;
    const LoadResult loaded = DatasetLoader().load(dir + "/accounts.csv", dir + "/transactions.csv");
    Analyzer analyzer = RuleFactory().create(RuleSettings());
    const Report report = analyzer.run(loaded.data);

    CHECK(report.analyzedCount() == 18);
    CHECK(report.countFor("Поріг") == 1);
    CHECK(report.countFor("Частота") == 2);
    CHECK(report.countFor("Відхилення") == 1);
    CHECK(report.countFor("Цикл") == 0);
    CHECK(report.countFor("Незвична велика сума") == 1);

    // Четверта й п'ята покупки по 1 грн за хвилину, а потім велика покупка на тому ж сайті.
    CHECK(report.suspiciousCount() == 3);
    CHECK(report.isSuspicious("T0015"));
    CHECK(report.isSuspicious("T0016"));
    CHECK(report.findingsFor("T0017").size() == 3); // поріг, відхилення і їхня комбінація
}

TEST_CASE("Analyzer: живий режим дає те саме, що пакетний")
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
    CHECK(observer.ids.size() == 6); // про кожну транзакцію, і про чесні теж
    CHECK(observer.hits == hits);
}

TEST_CASE("Analyzer: спостерігачі в пакетному режимі і відписка")
{
    RuleTestData data;
    data.pay(0, 1).pay(1, 1);
    Analyzer analyzer;
    RecordingObserver first;
    RecordingObserver second;
    analyzer.subscribe(&first);
    analyzer.subscribe(&first); // повторна підписка не дублює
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

TEST_CASE("Analyzer: некоректна транзакція в живому режимі нічого не псує")
{
    RuleTestData data;
    data.pay(10, 1).pay(20, 1).pay(30, 1);
    const auto& t = data.set().transactions();

    Analyzer analyzer;
    analyzer.addRule(std::make_unique<FrequencyRule>(FrequencyLimits{2, 60}));
    CHECK_THROWS_AS(analyzer.feed(t[0]), ValidationError); // ще не почали
    CHECK_THROWS_AS(analyzer.liveReport(), ValidationError);

    analyzer.start(data.set());
    analyzer.feed(t[1]);
    CHECK_THROWS_AS(analyzer.feed(t[0]), ValidationError); // час назад
    CHECK_THROWS_AS(analyzer.feed(t[1]), ValidationError); // повторний id
    // Якби відхилені транзакції потрапили у вікно правила, тут було б 4 операції і спрацювання.
    CHECK(analyzer.feed(t[2]).empty());
    CHECK(analyzer.liveReport().analyzedCount() == 2);
}
