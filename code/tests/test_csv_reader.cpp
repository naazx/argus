#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "argus/csv_reader.h"
#include "argus/errors.h"
#include "temp_file.h"

using namespace argus;
using Fields = std::vector<std::string>;

namespace {

const Fields kHeader = {"id", "owner", "kind"};

// Читає всі рядки; рядки з помилками пропускає.
std::vector<CsvRow> readAll(CsvReader& reader)
{
    std::vector<CsvRow> rows;
    CsvRow row;
    while (reader.next(row))
        rows.push_back(row);
    return rows;
}

} // namespace

TEST_CASE("CsvReader: звичайний файл")
{
    const TempFile file("id,owner,kind\nACC1,Олена,personal\nACC2,Петро,business\n");
    CsvReader reader(file.path(), kHeader);
    const auto rows = readAll(reader);

    REQUIRE(rows.size() == 2);
    CHECK(rows[0].fields == Fields{"ACC1", "Олена", "personal"});
    CHECK(rows[0].line == 2);
    CHECK(rows[1].line == 3);
}

TEST_CASE("CsvReader: лапки, пробіли, порожні рядки")
{
    const TempFile file("id,owner,kind\n"
                        "ACC1,\"Коваль, Петро\",personal\n"
                        "\n"
                        "ACC2,\"ТОВ \"\"Сонях\"\"\",business\n"
                        "  ACC3 ,  Ірина  , personal\n"
                        "ACC4,\"\",personal\n");
    CsvReader reader(file.path(), kHeader);
    const auto rows = readAll(reader);

    REQUIRE(rows.size() == 4);
    CHECK(rows[0].fields[1] == "Коваль, Петро");
    CHECK(rows[1].fields[1] == "ТОВ \"Сонях\"");
    CHECK(rows[1].line == 4); // порожній рядок пропущено, але нумерація збережена
    CHECK(rows[2].fields == Fields{"ACC3", "Ірина", "personal"});
    CHECK(rows[3].fields[1].empty());
}

TEST_CASE("CsvReader: файл з Excel (BOM і \\r\\n)")
{
    const TempFile file("\xEF\xBB\xBFid,owner,kind\r\nACC1,Олена,personal\r\n");
    CsvReader reader(file.path(), kHeader);
    const auto rows = readAll(reader);

    REQUIRE(rows.size() == 1);
    CHECK(rows[0].fields[2] == "personal");
}

TEST_CASE("CsvReader: помилки рядків не зупиняють читання")
{
    const TempFile file("id,owner,kind\n"
                        "ACC1,Олена\n"
                        "ACC2,\"Петро,personal\n"
                        "ACC3,\"Ірина\"x,personal\n"
                        "ACC4,Марко,personal\n");
    CsvReader reader(file.path(), kHeader);
    CsvRow row;

    CHECK_THROWS_AS(reader.next(row), ParseError); // мало полів
    CHECK_THROWS_AS(reader.next(row), ParseError); // незакрита лапка
    CHECK_THROWS_AS(reader.next(row), ParseError); // текст після лапки
    REQUIRE(reader.next(row));
    CHECK(row.fields[0] == "ACC4");
    CHECK(row.line == 5);
    CHECK_FALSE(reader.next(row));
}

TEST_CASE("CsvReader: номер рядка в помилці")
{
    const TempFile file("id,owner,kind\nACC1,Олена,personal\nACC2\n");
    CsvReader reader(file.path(), kHeader);
    CsvRow row;
    reader.next(row);
    try {
        reader.next(row);
        FAIL("очікувався ParseError");
    } catch (const ParseError& error) {
        CHECK(error.line() == 3);
        CHECK(std::string(error.what()).find(":3:") != std::string::npos);
    }
}

TEST_CASE("CsvReader: проблеми з файлом загалом")
{
    SUBCASE("файлу немає")
    {
        CHECK_THROWS_AS(CsvReader("/no/such/dir/accounts.csv", kHeader), FileError);
    }
    SUBCASE("не той заголовок")
    {
        const TempFile file("id,name,kind\nACC1,Олена,personal\n");
        CHECK_THROWS_AS(CsvReader(file.path(), kHeader), ParseError);
    }
    SUBCASE("порожній файл")
    {
        const TempFile file("");
        CsvReader reader(file.path(), kHeader);
        CsvRow row;
        CHECK(reader.empty());
        CHECK_FALSE(reader.next(row));
    }
    SUBCASE("тільки заголовок")
    {
        const TempFile file("id,owner,kind\n");
        CsvReader reader(file.path(), kHeader);
        CsvRow row;
        CHECK_FALSE(reader.empty());
        CHECK_FALSE(reader.next(row));
    }
}
