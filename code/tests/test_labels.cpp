#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "argus/dataset_loader.h"
#include "argus/errors.h"
#include "argus/labels.h"
#include "temp_file.h"

using namespace argus;

TEST_CASE("Labels: додавання і пошук")
{
    Labels labels;
    CHECK(labels.empty());

    labels.add("T1", "card_testing");
    labels.add("T2", "account_takeover");

    CHECK(labels.count() == 2);
    CHECK(labels.isFraud("T1"));
    CHECK_FALSE(labels.isFraud("T3"));
    CHECK(labels.scenarioOf("T2") == "account_takeover");
    CHECK(labels.scenarioOf("T3").empty());
}

TEST_CASE("Labels: некоректні мітки")
{
    Labels labels;
    labels.add("T1", "card_testing");
    CHECK_THROWS_AS(labels.add("T1", "money_mule"), ValidationError); // повторна мітка
    CHECK_THROWS_AS(labels.add("", "card_testing"), ValidationError);
    CHECK_THROWS_AS(labels.add("T2", ""), ValidationError);
    CHECK(labels.count() == 1);
}

TEST_CASE("DatasetLoader: читання labels.csv")
{
    const TempFile file("transaction_id,scenario\n"
                        "T1,card_testing\n"
                        "T2,\n"               // 3: немає сценарію
                        "T1,money_mule\n"     // 4: повторна мітка
                        "T3,account_takeover\n",
        "labels.csv");

    std::vector<ParseError> problems;
    const Labels labels = DatasetLoader().loadLabels(file.path(), problems);

    CHECK(labels.count() == 2);
    CHECK(labels.scenarioOf("T3") == "account_takeover");
    REQUIRE(problems.size() == 2);
    CHECK(problems[0].line() == 3);
    CHECK(problems[1].line() == 4);
}

TEST_CASE("DatasetLoader: проблеми з labels.csv загалом")
{
    std::vector<ParseError> problems;

    SUBCASE("не той заголовок")
    {
        const TempFile file("id,label\nT1,x\n", "labels.csv");
        CHECK_THROWS_AS(DatasetLoader().loadLabels(file.path(), problems), ParseError);
    }
    SUBCASE("файлу немає")
    {
        CHECK_THROWS_AS(DatasetLoader().loadLabels("/no/such/labels.csv", problems), FileError);
    }
    SUBCASE("лише заголовок: міток немає, але це не помилка читання")
    {
        const TempFile file("transaction_id,scenario\n", "labels.csv");
        CHECK(DatasetLoader().loadLabels(file.path(), problems).empty());
        REQUIRE(problems.size() == 1);
        CHECK(problems[0].line() == 0);
    }
}
