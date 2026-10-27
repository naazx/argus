#include <doctest/doctest.h>

#include "argus/datetime.h"
#include "argus/errors.h"

using namespace argus;

TEST_CASE("parseTimestamp: відомі значення")
{
    CHECK(parseTimestamp("1970-01-01 00:00:00") == 0);
    CHECK(parseTimestamp("2026-01-01 00:00:00") == 1'767'225'600);
    CHECK(parseTimestamp("2026-03-01 09:15:00") == 1'772'356'500);
}

TEST_CASE("parseTimestamp: високосні роки")
{
    CHECK_NOTHROW(parseTimestamp("2024-02-29 12:00:00"));
    CHECK_NOTHROW(parseTimestamp("2000-02-29 12:00:00")); // кратний 400 — високосний
    CHECK_THROWS_AS(parseTimestamp("2023-02-29 12:00:00"), ValidationError);
    CHECK_THROWS_AS(parseTimestamp("1900-02-29 12:00:00"), ValidationError); // кратний 100 — ні
    CHECK(parseTimestamp("2024-03-01 00:00:00") - parseTimestamp("2024-02-28 00:00:00") == 2 * 86'400);
}

TEST_CASE("parseTimestamp: граничні значення")
{
    CHECK_NOTHROW(parseTimestamp("2026-12-31 23:59:59"));
    CHECK_THROWS_AS(parseTimestamp("2026-04-31 10:00:00"), ValidationError);
    CHECK_THROWS_AS(parseTimestamp("2026-13-01 10:00:00"), ValidationError);
    CHECK_THROWS_AS(parseTimestamp("2026-00-10 10:00:00"), ValidationError);
    CHECK_THROWS_AS(parseTimestamp("2026-03-01 24:00:00"), ValidationError);
    CHECK_THROWS_AS(parseTimestamp("2026-03-01 10:60:00"), ValidationError);
}

TEST_CASE("parseTimestamp: некоректний формат")
{
    CHECK_THROWS_AS(parseTimestamp(""), ValidationError);
    CHECK_THROWS_AS(parseTimestamp("2026-03-01"), ValidationError);
    CHECK_THROWS_AS(parseTimestamp("01.03.2026 10:00:00"), ValidationError);
    CHECK_THROWS_AS(parseTimestamp("2026-03-01T10:00:00"), ValidationError);
    CHECK_THROWS_AS(parseTimestamp("2026-0a-01 10:00:00"), ValidationError);
}

TEST_CASE("formatTimestamp")
{
    CHECK(formatTimestamp(0) == "1970-01-01 00:00:00");
    CHECK(formatTimestamp(-1) == "1969-12-31 23:59:59");

    for (const char* text : {"2026-03-01 09:15:00", "2024-02-29 23:59:59", "2000-01-01 00:00:01"})
        CHECK(formatTimestamp(parseTimestamp(text)) == text);
}
