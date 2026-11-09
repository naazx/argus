#pragma once

#include <cstddef>
#include <string>

#include "argus/json_value.h"

namespace argus {

// Розбирач JSON методом рекурсивного спуску: на кожне правило граматики — свій метод
// (значення, об'єкт, масив, рядок, число), і вони викликають одне одного так само, як
// значення JSON вкладаються одне в одне. Один прохід по тексту, O(n).
//
// Підтримує все з RFC 8259: екранування в рядках, \uXXXX разом із сурогатними парами
// (результат — UTF-8), числа з дробовою частиною й експонентою. Глибина вкладення обмежена,
// щоб зловмисний файл з тисячами «[» не переповнив стек рекурсії.
class JsonParser {
public:
    // Парсер лише дивиться на text, не копіює його: text має жити, доки працює parse.
    JsonParser(const std::string& text, std::string source);

    // Кидає ParseError з рядком і стовпчиком першої помилки.
    JsonValue parse();

private:
    JsonValue parseValue(int depth);
    JsonValue parseObject(int depth);
    JsonValue parseArray(int depth);
    std::string parseString();
    JsonValue parseNumber();
    JsonValue parseLiteral(const char* word, JsonValue value);
    unsigned parseHex4();
    static void appendUtf8(std::string& out, unsigned codePoint);

    void skipWhitespace();
    bool atEnd() const noexcept { return pos_ >= text_.size(); }
    char peek() const noexcept { return atEnd() ? '\0' : text_[pos_]; }
    void expect(char c);
    [[noreturn]] void fail(const std::string& reason) const;

    static constexpr int kMaxDepth = 64;

    const std::string& text_;
    std::string source_;
    std::size_t pos_ = 0;
};

} // namespace argus
