#include <doctest/doctest.h>

#include "argus/errors.h"
#include "argus/money.h"

using namespace argus;

TEST_CASE("parseMoney: звичайні записи")
{
    CHECK(parseMoney("125.50") == 12'550);
    CHECK(parseMoney("125,50") == 12'550);
    CHECK(parseMoney("125.5") == 12'550);
    CHECK(parseMoney("125") == 12'500);
    CHECK(parseMoney("0.01") == 1);
    CHECK(parseMoney("-3.20") == -320);
}

TEST_CASE("parseMoney: некоректні записи")
{
    for (const char* text : {"", "-", "abc", "12a", "1.234", "1..2", ".5", "5.", "1 000", "1e5"})
        CHECK_THROWS_AS(parseMoney(text), ValidationError);
}

TEST_CASE("parseMoney: межа розміру")
{
    CHECK(parseMoney("999999999999999.99") == 99'999'999'999'999'999);
    CHECK_THROWS_AS(parseMoney("1000000000000000"), ValidationError);
}

TEST_CASE("formatMoney")
{
    CHECK(formatMoney(12'550) == "125.50");
    CHECK(formatMoney(5) == "0.05");
    CHECK(formatMoney(0) == "0.00");
    CHECK(formatMoney(-150) == "-1.50");
}
