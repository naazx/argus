#include <doctest/doctest.h>

#include "argus/dataset_loader.h"
#include "temp_file.h"

using namespace argus;

namespace {

const char* kAccounts = "id,owner,kind\n"
                        "ACC1,Олена Іваненко,personal\n"
                        "ACC2,Петро Коваль,personal\n"
                        "SHOP,Кав'ярня «Зерно»,merchant\n";

const char* kTransactionsHeader = "id,timestamp,from,to,amount,type\n";

} // namespace

TEST_CASE("DatasetLoader: коректні дані")
{
    const TempFile accounts(kAccounts, "accounts.csv");
    const TempFile transactions(std::string(kTransactionsHeader)
            + "T1,2026-03-01 09:00:00,ACC1,SHOP,65.00,payment\n"
              "T2,2026-03-01 10:30:00,ACC1,ACC2,1500,transfer\n"
              "T3,2026-03-01 12:00:00,ACC2,,200.00,withdrawal\n"
              "T4,2026-03-02 08:00:00,,ACC1,1000.00,deposit\n",
        "transactions.csv");

    const LoadResult result = DatasetLoader().load(accounts.path(), transactions.path());

    CHECK(result.problems.empty());
    CHECK(result.data.accounts().size() == 3);
    CHECK(result.data.transactionCount() == 4);
    CHECK(result.data.outgoing("ACC1").size() == 2);
    CHECK(result.data.transactions()[1].amount() == 150'000);
}

TEST_CASE("DatasetLoader: погані рядки збираються, решта завантажується")
{
    const TempFile accounts(std::string(kAccounts) + "BAD,Хтось,vip\n", "accounts.csv");
    const TempFile transactions(std::string(kTransactionsHeader)
            + "T1,2026-03-01 09:00:00,ACC1,SHOP,10.00,payment\n"   // 2: добре
              "T2,not-a-date,ACC1,SHOP,10.00,payment\n"            // 3: час
              "T3,2026-03-01 09:05:00,ACC1,SHOP,-5,payment\n"      // 4: сума
              "T4,2026-03-01 09:06:00,ACC1,NOPE,5.00,payment\n"    // 5: рахунок
              "T5,2026-03-01 08:00:00,ACC1,SHOP,7.00,payment\n"    // 6: добре, але раніше за T1
              "T1,2026-03-01 09:10:00,ACC2,SHOP,3.00,payment\n",   // 7: повторний id
        "transactions.csv");

    const LoadResult result = DatasetLoader().load(accounts.path(), transactions.path());

    REQUIRE(result.data.transactionCount() == 2);
    CHECK(result.data.transactions()[0].id() == "T5"); // відсортовано за часом
    CHECK(result.data.transactions()[1].id() == "T1");

    REQUIRE(result.problems.size() == 5);
    CHECK(result.problems[0].file() == "accounts.csv");
    CHECK(result.problems[0].line() == 5);
    const std::size_t expectedLines[] = {3, 4, 5, 7}; // по порядку, хоч знайдені на різних етапах
    for (std::size_t i = 0; i < 4; ++i) {
        CHECK(result.problems[i + 1].file() == "transactions.csv");
        CHECK(result.problems[i + 1].line() == expectedLines[i]);
    }
}

TEST_CASE("DatasetLoader: порожні файли")
{
    const TempFile accounts(kAccounts, "accounts.csv");

    SUBCASE("зовсім порожній")
    {
        const TempFile transactions("", "transactions.csv");
        const LoadResult result = DatasetLoader().load(accounts.path(), transactions.path());
        CHECK(result.data.transactionCount() == 0);
        REQUIRE(result.problems.size() == 1);
        CHECK(result.problems[0].line() == 0);
    }
    SUBCASE("лише заголовок")
    {
        const TempFile transactions(kTransactionsHeader, "transactions.csv");
        const LoadResult result = DatasetLoader().load(accounts.path(), transactions.path());
        CHECK(result.data.transactionCount() == 0);
        CHECK(result.problems.size() == 1);
    }
}

TEST_CASE("DatasetLoader: приклади з папки data/ читаються без помилок")
{
    const std::filesystem::path dir = ARGUS_DATA_DIR;
    const LoadResult result = DatasetLoader().load(dir / "accounts.csv", dir / "transactions.csv");

    for (const auto& problem : result.problems)
        INFO(problem.what());
    CHECK(result.problems.empty());
    CHECK(result.data.accounts().size() == 7);
    CHECK(result.data.transactionCount() == 18);
    CHECK(result.data.findAccount("BIZ001")->owner() == "ТОВ \"Сонях\"");
}

TEST_CASE("DatasetLoader: файлу немає")
{
    const TempFile accounts(kAccounts, "accounts.csv");
    CHECK_THROWS_AS(DatasetLoader().load(accounts.path(), "/no/such/transactions.csv"), FileError);
}
