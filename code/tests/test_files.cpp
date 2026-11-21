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

TEST_CASE("RuleSettingsFile: what is saved reads back")
{
    RuleSettings settings;
    settings.thresholdEnabled = false;
    settings.threshold.personal = 12'345'67;
    settings.frequency = {7, 90};
    settings.deviation.maxZScore = 2.5;
    settings.cycle = {4, 7'200};
    settings.deviation.perType = false;
    settings.composites.front().children.back().amount = 999'99;

    RuleNode cycle;
    cycle.kind = RuleNode::Kind::Cycle;
    cycle.weight = 2.0;
    RuleNode frequency;
    frequency.kind = RuleNode::Kind::Frequency;
    RuleNode weighted;
    weighted.kind = RuleNode::Kind::Weighted;
    weighted.name = "Busy or circular";
    weighted.threshold = 0.4;
    weighted.children = {cycle, frequency};
    settings.composites.push_back(weighted);

    const TempFile file("", "rules.json");
    RuleSettingsFile().save(file.path(), settings);
    CHECK(readAll(file.path()).find("\"personal\": \"12345.67\"") != std::string::npos);

    const RuleSettings back = RuleSettingsFile().load(file.path());
    CHECK_FALSE(back.thresholdEnabled);
    CHECK(back.threshold.personal == 12'345'67);
    CHECK(back.frequency.maxCount == 7);
    CHECK(back.frequency.window == 90);
    CHECK(back.deviation.maxZScore == 2.5);
    CHECK(back.cycle.maxLength == 4);
    CHECK(back.cycle.window == 7'200);
    CHECK_FALSE(back.deviation.perType);
    REQUIRE(back.composites.size() == 2);
    CHECK(back.composites[0].children.back().amount == 999'99);
    const RuleNode& readBack = back.composites[1];
    CHECK(readBack.kind == RuleNode::Kind::Weighted);
    CHECK(readBack.name == "Busy or circular");
    CHECK(readBack.threshold == 0.4);
    REQUIRE(readBack.children.size() == 2);
    CHECK(readBack.children[0].kind == RuleNode::Kind::Cycle);
    CHECK(readBack.children[0].weight == 2.0);
    CHECK(RuleFactory().create(back).ruleCount() == 5);
}

TEST_CASE("RuleSettingsFile: files from version 1.0 keep their composite rule")
{
    const auto load = [](const char* json) { return RuleSettingsFile::fromJson(JsonValue::parse(json)); };
    const RuleSettings changed = load(R"({"unusualLargeAmount": {"enabled": true, "minAmount": "500.00"}})");
    REQUIRE(changed.composites.size() == 1);
    CHECK(changed.composites[0].children.back().amount == 500'00);
    CHECK(load(R"({"unusualLargeAmount": {"enabled": false}})").composites.empty());
}

TEST_CASE("RuleSettingsFile: missing fields get defaults")
{
    const RuleSettings back = RuleSettingsFile::fromJson(JsonValue::parse(R"({"frequency": {"maxCount": 5}})"));
    CHECK(back.frequency.maxCount == 5);
    CHECK(back.frequency.window == RuleSettings().frequency.window);
    CHECK(back.cycleEnabled);
}

TEST_CASE("RuleSettingsFile: invalid content")
{
    const auto load = [](const char* json) { return RuleSettingsFile::fromJson(JsonValue::parse(json)); };
    CHECK_THROWS_AS(load("[]"), ValidationError);
    CHECK_THROWS_AS(load(R"({"frequency": 3})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"frequency": {"maxCount": "3"}})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"frequency": {"maxCount": 2.5}})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"frequency": {"maxCount": -1}})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"threshold": {"personal": 100}})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"threshold": {"personal": "abc"}})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"cycle": {"maxLength": 2}})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"cycle": {"enabled": 1}})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"composites": {}})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"composites": [{"kind": "both", "name": "X"}]})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"composites": [{"kind": "all", "name": "Empty", "children": []}]})"), ValidationError);
    CHECK_THROWS_AS(load(R"({"composites": [{"kind": "deviation"}]})"), ValidationError);

    CHECK_THROWS_AS(RuleSettingsFile().load("/no/such/rules.json"), FileError);
    const TempFile broken("{ not json", "rules.json");
    CHECK_THROWS_AS(RuleSettingsFile().load(broken.path()), ParseError);
}

TEST_CASE("ReportWriter: CSV and JSON")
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
               "T4,1970-01-01 00:00:03,ACC1,SHOP,1.00,Frequency,0.67,\"4 transactions in 60 s, allowed at most 3\"\n");
    }
    SUBCASE("JSON")
    {
        const TempFile file("", "report.JSON");
        ReportWriter::forFile(file.path())->write(file.path(), report, data.set());
        const JsonValue json = JsonValue::parse(readAll(file.path()));
        CHECK(json.find("analyzedTransactions")->asNumber() == 4);
        CHECK(json.find("rules")->items()[0].find("hits")->asNumber() == 1);
        const JsonValue& finding = json.find("findings")->items()[0];
        CHECK(finding.find("transactionId")->asString() == "T4");
        CHECK(finding.find("amount")->asString() == "1.00");
    }
    SUBCASE("unknown format and a failed write")
    {
        CHECK_THROWS_AS(ReportWriter::forFile("report.txt"), ValidationError);
        CHECK_THROWS_AS(CsvReportWriter().write("/no/such/dir/report.csv", report, data.set()), FileError);
    }
}

TEST_CASE("RuleSettingsFile: the data/ sample reads")
{
    const RuleSettings settings = RuleSettingsFile().load(std::string(ARGUS_DATA_DIR) + "/rules-precise.json");
    CHECK_FALSE(settings.deviationEnabled);
    CHECK(settings.composites.size() == 1);
    CHECK(RuleFactory().create(settings).ruleCount() == 4);
}
