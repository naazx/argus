#include <doctest/doctest.h>

#include <fstream>
#include <iterator>
#include <memory>
#include <string>

#include "argus/errors.h"
#include "argus/frequency_rule.h"
#include "argus/json_value.h"
#include "argus/report_writer.h"
#include "argus/rule_settings_file.h"
#include "rule_test_data.h"
#include "temp_file.h"

using namespace argus;

namespace {

std::string readAll(const std::filesystem::path& file)
{
    std::ifstream input(file, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
}

} // namespace

TEST_CASE("RuleSettingsFile: збережене читається назад")
{
    RuleSettings settings;
    settings.thresholdEnabled = false;
    settings.threshold.personal = 12'345'67;
    settings.frequency = {7, 90};
    settings.deviation.maxZScore = 2.5;
    settings.cycle = {4, 7'200};
    settings.combinedMinAmount = 999'99;

    const TempFile file("", "rules.json");
    RuleSettingsFile().save(file.path(), settings);
    CHECK(readAll(file.path()).find("\"personal\": \"12345.67\"") != std::string::npos); // гроші рядком

    const RuleSettings back = RuleSettingsFile().load(file.path());
    CHECK_FALSE(back.thresholdEnabled);
    CHECK(back.threshold.personal == 12'345'67);
    CHECK(back.frequency.maxCount == 7);
    CHECK(back.frequency.window == 90);
    CHECK(back.deviation.maxZScore == 2.5);
    CHECK(back.cycle.maxLength == 4);
    CHECK(back.cycle.window == 7'200);
    CHECK(back.combinedMinAmount == 999'99);
}

TEST_CASE("RuleSettingsFile: відсутні поля — стандартні")
{
    const RuleSettings back = RuleSettingsFile::fromJson(JsonValue::parse(R"({"frequency": {"maxCount": 5}})"));
    CHECK(back.frequency.maxCount == 5);
    CHECK(back.frequency.window == RuleSettings().frequency.window);
    CHECK(back.cycleEnabled);
}

TEST_CASE("RuleSettingsFile: некоректний вміст")
{
    const auto load = [](const char* json) { return RuleSettingsFile::fromJson(JsonValue::parse(json)); };
    CHECK_THROWS_AS(load("[]"), ValidationError);
    CHECK_THROWS_AS(load(R"({"frequency": 3})"), ValidationError);                  // розділ не об'єкт
    CHECK_THROWS_AS(load(R"({"frequency": {"maxCount": "3"}})"), ValidationError);  // рядок замість числа
    CHECK_THROWS_AS(load(R"({"frequency": {"maxCount": 2.5}})"), ValidationError);  // не ціле
    CHECK_THROWS_AS(load(R"({"frequency": {"maxCount": -1}})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"threshold": {"personal": 100}})"), ValidationError);  // сума числом, а не рядком
    CHECK_THROWS_AS(load(R"({"threshold": {"personal": "abc"}})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"cycle": {"maxLength": 2}})"), ValidationError);       // перевіряє CycleRule
    CHECK_THROWS_AS(load(R"({"cycle": {"enabled": 1}})"), ValidationError);

    CHECK_THROWS_AS(RuleSettingsFile().load("/no/such/rules.json"), FileError);
    const TempFile broken("{ not json", "rules.json");
    CHECK_THROWS_AS(RuleSettingsFile().load(broken.path()), ParseError);
}

TEST_CASE("ReportWriter: CSV і JSON")
{
    RuleTestData data;
    data.pay(0, 1).pay(1, 1).pay(2, 1).pay(3, 1);
    auto rule = std::make_unique<FrequencyRule>(FrequencyLimits{3, 60});
    const Report report = data.run(std::move(rule));
    REQUIRE(report.findings().size() == 1);

    SUBCASE("CSV")
    {
        const TempFile file("", "report.csv");
        ReportWriter::forFile(file.path())->write(file.path(), report, data.set());
        CHECK(readAll(file.path())
            == "transaction_id,timestamp,from,to,amount,rule,score,reason\n"
               "T4,1970-01-01 00:00:03,ACC1,SHOP,1.00,Частота,0.67,\"операцій за 60 с: 4, допустимо не більше 3\"\n");
    }
    SUBCASE("JSON")
    {
        const TempFile file("", "report.JSON"); // розширення без урахування регістру
        ReportWriter::forFile(file.path())->write(file.path(), report, data.set());
        const JsonValue json = JsonValue::parse(readAll(file.path()));
        CHECK(json.find("analyzedTransactions")->asNumber() == 4);
        CHECK(json.find("rules")->items()[0].find("hits")->asNumber() == 1);
        const JsonValue& finding = json.find("findings")->items()[0];
        CHECK(finding.find("transactionId")->asString() == "T4");
        CHECK(finding.find("amount")->asString() == "1.00");
    }
    SUBCASE("невідомий формат і запис, що не вдався")
    {
        CHECK_THROWS_AS(ReportWriter::forFile("report.txt"), ValidationError);
        CHECK_THROWS_AS(CsvReportWriter().write("/no/such/dir/report.csv", report, data.set()), FileError);
    }
}

TEST_CASE("RuleSettingsFile: приклад з папки data/ читається")
{
    const RuleSettings settings = RuleSettingsFile().load(std::string(ARGUS_DATA_DIR) + "/rules-precise.json");
    CHECK_FALSE(settings.deviationEnabled);
    CHECK(settings.combinedEnabled);
    CHECK(RuleFactory().create(settings).ruleCount() == 4);
}
