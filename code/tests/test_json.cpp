#include <doctest/doctest.h>

#include <string>

#include "argus/errors.h"
#include "argus/json_value.h"

using namespace argus;

namespace {

// Повідомлення про помилку розбору (з рядком і стовпчиком) або порожній рядок, якщо помилки немає.
std::string parseError(const std::string& text)
{
    try {
        JsonValue::parse(text, "test.json");
    } catch (const ParseError& error) {
        return error.what();
    }
    return "";
}

} // namespace

TEST_CASE("JSON: прості значення")
{
    CHECK(JsonValue::parse("null").isNull());
    CHECK(JsonValue::parse("true").asBool());
    CHECK_FALSE(JsonValue::parse(" false ").asBool());
    CHECK(JsonValue::parse("42").asNumber() == 42);
    CHECK(JsonValue::parse("-0.5").asNumber() == -0.5);
    CHECK(JsonValue::parse("1.5e3").asNumber() == 1500);
    CHECK(JsonValue::parse("\"Привіт\"").asString() == "Привіт");
}

TEST_CASE("JSON: вкладені об'єкти й масиви")
{
    const JsonValue root = JsonValue::parse(R"({
        "name": "Argus",
        "rules": [ {"id": 1}, {"id": 2, "on": true} ],
        "empty": {}, "list": []
    })");

    CHECK(root.find("name")->asString() == "Argus");
    const auto& rules = root.find("rules")->items();
    REQUIRE(rules.size() == 2);
    CHECK(rules[1].find("on")->asBool());
    CHECK(root.find("empty")->keys().empty());
    CHECK(root.find("list")->items().empty());
    CHECK(root.find("missing") == nullptr);
    CHECK(root.keys() == std::vector<std::string>{"name", "rules", "empty", "list"}); // порядок збережено
}

TEST_CASE("JSON: екранування і Unicode")
{
    CHECK(JsonValue::parse(R"("a\"b\\c\/d\n")").asString() == "a\"b\\c/d\n");
    CHECK(JsonValue::parse(R"("\u0444")").asString() == "ф");
    CHECK(JsonValue::parse(R"("\ud83d\ude00")").asString() == "\xF0\x9F\x98\x80"); // 😀 — сурогатна пара
}

TEST_CASE("JSON: помилки з місцем")
{
    CHECK(parseError("{\"a\": 1,}") == "test.json:1: стовпчик 9: очікувалась назва поля в лапках");
    CHECK(parseError("[1, 2\n, 3") == "test.json:2: стовпчик 4: несподіваний кінець тексту, очікувалось «]»");
    CHECK(parseError("{\"ключ\": tru}") == "test.json:1: стовпчик 10: очікувалось «true»");
    CHECK(parseError("\"не закрито") != "");
    CHECK(parseError("01") != "");        // нуль на початку числа JSON забороняє
    CHECK(parseError("+1") != "");
    CHECK(parseError(".5") != "");
    CHECK(parseError("1.") != "");
    CHECK(parseError("{} []") != "");     // зайве після кінця
    CHECK(parseError("{\"a\":1,\"a\":2}") != ""); // поле повторюється
    CHECK(parseError("\"\\x\"") != "");   // невідоме екранування
    CHECK(parseError("\"\\udc00\"") != ""); // молодший сурогат без старшого
    CHECK(parseError("") != "");
    CHECK(parseError(std::string(100, '[') + std::string(100, ']')) != ""); // занадто глибоко
    CHECK(parseError(std::string(50, '[') + std::string(50, ']')) == "");  // а так можна
}

TEST_CASE("JSON: тип не той")
{
    const JsonValue number = JsonValue::parse("5");
    CHECK_THROWS_AS(number.asString(), ValidationError);
    CHECK_THROWS_AS(number.items(), ValidationError);
    CHECK_THROWS_AS(number.find("a"), ValidationError);
}

TEST_CASE("JSON: запис і читання назад")
{
    JsonValue root = JsonValue::object();
    root.set("text", "лапки \" і\nновий рядок");
    root.set("integer", 10);
    root.set("fraction", 0.1);
    root.set("big", 1234567890123LL);
    root.set("flag", false);
    root.set("nothing", JsonValue());
    JsonValue list = JsonValue::array();
    list.push(1);
    list.push("два");
    root.set("list", list);
    root.set("integer", 11); // set замінює наявне поле

    const std::string text = root.dump();
    CHECK(text.find("\"integer\": 11,") != std::string::npos); // ціле без «.0»

    const JsonValue back = JsonValue::parse(text);
    CHECK(back.find("text")->asString() == "лапки \" і\nновий рядок");
    CHECK(back.find("integer")->asNumber() == 11);
    CHECK(back.find("fraction")->asNumber() == 0.1); // %.17g — те саме double
    CHECK(back.find("big")->asNumber() == 1234567890123.0);
    CHECK(back.find("nothing")->isNull());
    CHECK(back.find("list")->items()[1].asString() == "два");
    CHECK(back.keys().size() == 7);
}
