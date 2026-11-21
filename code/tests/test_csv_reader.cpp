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

std::vector<CsvRow> readAll(CsvReader& reader)
{
    std::vector<CsvRow> rows;
    CsvRow row;
    while (reader.next(row))
        rows.push_back(row);
    return rows;
}

} // namespace

TEST_CASE("CsvReader: plain file")
{
    const TempFile file("id,owner,kind\nACC1,Olena,personal\nACC2,Petro,business\n");
    CsvReader reader(file.path(), kHeader);
    const auto rows = readAll(reader);

    REQUIRE(rows.size() == 2);
    CHECK(rows[0].fields == Fields{"ACC1", "Olena", "personal"});
    CHECK(rows[0].line == 2);
    CHECK(rows[1].line == 3);
}

TEST_CASE("CsvReader: quotes, spaces, empty lines")
{
    const TempFile file("id,owner,kind\n"
                        "ACC1,\"Koval, Petro\",personal\n"
                        "\n"
                        "ACC2,\"\"\"Sunflower\"\" Ltd\",business\n"
                        "  ACC3 ,  Iryna  , personal\n"
                        "ACC4,\"\",personal\n");
    CsvReader reader(file.path(), kHeader);
    const auto rows = readAll(reader);

    REQUIRE(rows.size() == 4);
    CHECK(rows[0].fields[1] == "Koval, Petro");
    CHECK(rows[1].fields[1] == "\"Sunflower\" Ltd");
    CHECK(rows[1].line == 4);
    CHECK(rows[2].fields == Fields{"ACC3", "Iryna", "personal"});
    CHECK(rows[3].fields[1].empty());
}

TEST_CASE("CsvReader: file from Excel (BOM and \\r\\n)")
{
    const TempFile file("\xEF\xBB\xBFid,owner,kind\r\nACC1,Olena,personal\r\n");
    CsvReader reader(file.path(), kHeader);
    const auto rows = readAll(reader);

    REQUIRE(rows.size() == 1);
    CHECK(rows[0].fields[2] == "personal");
}

TEST_CASE("CsvReader: bad lines do not stop reading")
{
    const TempFile file("id,owner,kind\n"
                        "ACC1,Olena\n"
                        "ACC2,\"Petro,personal\n"
                        "ACC3,\"Iryna\"x,personal\n"
                        "ACC4,Marko,personal\n");
    CsvReader reader(file.path(), kHeader);
    CsvRow row;

    CHECK_THROWS_AS(reader.next(row), ParseError);
    CHECK_THROWS_AS(reader.next(row), ParseError);
    CHECK_THROWS_AS(reader.next(row), ParseError);
    REQUIRE(reader.next(row));
    CHECK(row.fields[0] == "ACC4");
    CHECK(row.line == 5);
    CHECK_FALSE(reader.next(row));
}

TEST_CASE("CsvReader: line number in the error")
{
    const TempFile file("id,owner,kind\nACC1,Olena,personal\nACC2\n");
    CsvReader reader(file.path(), kHeader);
    CsvRow row;
    reader.next(row);
    try {
        reader.next(row);
        FAIL("expected ParseError");
    } catch (const ParseError& error) {
        CHECK(error.line() == 3);
        CHECK(std::string(error.what()).find(":3:") != std::string::npos);
    }
}

TEST_CASE("CsvReader: problems with the whole file")
{
    SUBCASE("file is missing")
    {
        CHECK_THROWS_AS(CsvReader("/no/such/dir/accounts.csv", kHeader), FileError);
    }
    SUBCASE("wrong header")
    {
        const TempFile file("id,name,kind\nACC1,Olena,personal\n");
        CHECK_THROWS_AS(CsvReader(file.path(), kHeader), ParseError);
    }
    SUBCASE("empty file")
    {
        const TempFile file("");
        CsvReader reader(file.path(), kHeader);
        CsvRow row;
        CHECK(reader.empty());
        CHECK_FALSE(reader.next(row));
    }
    SUBCASE("header only")
    {
        const TempFile file("id,owner,kind\n");
        CsvReader reader(file.path(), kHeader);
        CsvRow row;
        CHECK_FALSE(reader.empty());
        CHECK_FALSE(reader.next(row));
    }
}
