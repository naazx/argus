#pragma once

#include <cstddef>
#include <string>

#include "argus/json_value.h"

namespace argus {

class JsonParser {
public:
    JsonParser(const std::string& text, std::string source);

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
