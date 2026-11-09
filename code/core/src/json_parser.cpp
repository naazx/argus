#include "argus/json_parser.h"

#include <cstdlib>
#include <cstring>
#include <utility>

#include "argus/errors.h"

namespace argus {

namespace {

bool isDigit(char c)
{
    return c >= '0' && c <= '9';
}

} // namespace

JsonParser::JsonParser(const std::string& text, std::string source)
    : text_(text)
    , source_(std::move(source))
{
}

JsonValue JsonParser::parse()
{
    skipWhitespace();
    JsonValue value = parseValue(0);
    skipWhitespace();
    if (!atEnd())
        fail("зайві символи після кінця JSON");
    return value;
}

// Вибір правила граматики за першим символом: { — об'єкт, [ — масив, " — рядок і так далі.
JsonValue JsonParser::parseValue(int depth)
{
    if (depth > kMaxDepth)
        fail("занадто глибоке вкладення");

    switch (peek()) {
    case '{': return parseObject(depth + 1);
    case '[': return parseArray(depth + 1);
    case '"': return JsonValue(parseString());
    case 't': return parseLiteral("true", JsonValue(true));
    case 'f': return parseLiteral("false", JsonValue(false));
    case 'n': return parseLiteral("null", JsonValue());
    default:
        if (peek() == '-' || isDigit(peek()))
            return parseNumber();
        fail(atEnd() ? "несподіваний кінець тексту" : std::string("несподіваний символ «") + peek() + "»");
    }
}

// object = '{' [ string ':' value { ',' string ':' value } ] '}'
JsonValue JsonParser::parseObject(int depth)
{
    expect('{');
    JsonValue object = JsonValue::object();
    skipWhitespace();
    if (peek() == '}') {
        ++pos_;
        return object;
    }
    while (true) {
        skipWhitespace();
        if (peek() != '"')
            fail("очікувалась назва поля в лапках");
        const std::string key = parseString();
        if (object.find(key) != nullptr)
            fail("поле «" + key + "» повторюється");
        skipWhitespace();
        expect(':');
        skipWhitespace();
        object.set(key, parseValue(depth)); // рекурсія: значення поля може бути будь-яким
        skipWhitespace();
        if (peek() == ',') {
            ++pos_;
            continue;
        }
        expect('}'); // кома після останнього поля в JSON заборонена — expect це і зловить
        return object;
    }
}

// array = '[' [ value { ',' value } ] ']'
JsonValue JsonParser::parseArray(int depth)
{
    expect('[');
    JsonValue array = JsonValue::array();
    skipWhitespace();
    if (peek() == ']') {
        ++pos_;
        return array;
    }
    while (true) {
        skipWhitespace();
        array.push(parseValue(depth));
        skipWhitespace();
        if (peek() == ',') {
            ++pos_;
            continue;
        }
        expect(']');
        return array;
    }
}

std::string JsonParser::parseString()
{
    expect('"');
    std::string result;
    while (true) {
        if (atEnd())
            fail("рядок не закрито лапками");
        const char c = text_[pos_++];
        if (c == '"')
            return result;
        if (static_cast<unsigned char>(c) < 0x20)
            fail("керівний символ усередині рядка (кінець рядка треба писати як \\n)");
        if (c != '\\') {
            result += c;
            continue;
        }
        if (atEnd())
            fail("рядок не закрито лапками");
        switch (text_[pos_++]) {
        case '"': result += '"'; break;
        case '\\': result += '\\'; break;
        case '/': result += '/'; break;
        case 'b': result += '\b'; break;
        case 'f': result += '\f'; break;
        case 'n': result += '\n'; break;
        case 'r': result += '\r'; break;
        case 't': result += '\t'; break;
        case 'u': {
            unsigned code = parseHex4();
            // Символи поза основною площиною Unicode (наприклад, емодзі) пишуться двома
            // \u-послідовностями — сурогатною парою, яку треба склеїти в один код.
            if (code >= 0xD800 && code <= 0xDBFF) {
                if (text_.compare(pos_, 2, "\\u") != 0)
                    fail("після старшого сурогату має йти молодший \\uDC00–\\uDFFF");
                pos_ += 2;
                const unsigned low = parseHex4();
                if (low < 0xDC00 || low > 0xDFFF)
                    fail("некоректна сурогатна пара");
                code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
            } else if (code >= 0xDC00 && code <= 0xDFFF) {
                fail("молодший сурогат без старшого");
            }
            appendUtf8(result, code);
            break;
        }
        default:
            --pos_;
            fail("невідома послідовність екранування");
        }
    }
}

unsigned JsonParser::parseHex4()
{
    unsigned value = 0;
    for (int i = 0; i < 4; ++i) {
        if (atEnd())
            fail("незавершене \\u");
        const char c = text_[pos_++];
        value <<= 4;
        if (isDigit(c))
            value |= static_cast<unsigned>(c - '0');
        else if (c >= 'a' && c <= 'f')
            value |= static_cast<unsigned>(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F')
            value |= static_cast<unsigned>(c - 'A' + 10);
        else
            fail("після \\u мають іти 4 шістнадцяткові цифри");
    }
    return value;
}

// Код символу Unicode → 1–4 байти UTF-8.
void JsonParser::appendUtf8(std::string& out, unsigned codePoint)
{
    if (codePoint < 0x80) {
        out += static_cast<char>(codePoint);
    } else if (codePoint < 0x800) {
        out += static_cast<char>(0xC0 | (codePoint >> 6));
        out += static_cast<char>(0x80 | (codePoint & 0x3F));
    } else if (codePoint < 0x10000) {
        out += static_cast<char>(0xE0 | (codePoint >> 12));
        out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (codePoint & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (codePoint >> 18));
        out += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (codePoint & 0x3F));
    }
}

// number = [ '-' ] ( '0' | 1-9 {цифри} ) [ '.' цифри ] [ ('e'|'E') ['+'|'-'] цифри ]
// Спершу перевіряємо форму за граматикою JSON (strtod приймає більше: «+1», «.5», «0x10»),
// а саме перетворення на double віддаємо strtod.
JsonValue JsonParser::parseNumber()
{
    const std::size_t start = pos_;
    if (peek() == '-')
        ++pos_;
    if (peek() == '0') {
        ++pos_;
    } else if (isDigit(peek())) {
        while (isDigit(peek()))
            ++pos_;
    } else {
        fail("після «-» має йти цифра");
    }
    if (peek() == '.') {
        ++pos_;
        if (!isDigit(peek()))
            fail("після крапки в числі має йти цифра");
        while (isDigit(peek()))
            ++pos_;
    }
    if (peek() == 'e' || peek() == 'E') {
        ++pos_;
        if (peek() == '+' || peek() == '-')
            ++pos_;
        if (!isDigit(peek()))
            fail("в експоненті числа має бути цифра");
        while (isDigit(peek()))
            ++pos_;
    }

    const std::string number = text_.substr(start, pos_ - start);
    const double value = std::strtod(number.c_str(), nullptr);
    try {
        return JsonValue(value);
    } catch (const ValidationError&) {
        fail("число «" + number + "» завелике");
    }
}

JsonValue JsonParser::parseLiteral(const char* word, JsonValue value)
{
    const std::size_t length = std::strlen(word);
    if (text_.compare(pos_, length, word) != 0)
        fail(std::string("очікувалось «") + word + "»");
    pos_ += length;
    return value;
}

void JsonParser::skipWhitespace()
{
    while (!atEnd() && (peek() == ' ' || peek() == '\t' || peek() == '\n' || peek() == '\r'))
        ++pos_;
}

void JsonParser::expect(char c)
{
    if (peek() != c) {
        fail(atEnd() ? std::string("несподіваний кінець тексту, очікувалось «") + c + "»"
                     : std::string("очікувалось «") + c + "», а знайдено «" + peek() + "»");
    }
    ++pos_;
}

// Рядок і стовпчик рахуємо лише тоді, коли сталася помилка: під час звичайного розбору це зайве.
void JsonParser::fail(const std::string& reason) const
{
    std::size_t line = 1;
    std::size_t column = 1;
    for (std::size_t i = 0; i < pos_ && i < text_.size(); ++i) {
        if (text_[i] == '\n') {
            ++line;
            column = 1;
        } else if ((static_cast<unsigned char>(text_[i]) & 0xC0) != 0x80) {
            ++column; // байти-продовження UTF-8 не рахуємо: «ф» — один стовпчик, а не два
        }
    }
    throw ParseError(source_, line, "стовпчик " + std::to_string(column) + ": " + reason);
}

} // namespace argus
