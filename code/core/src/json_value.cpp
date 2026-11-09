#include "argus/json_value.h"

#include <cmath>
#include <cstdio>
#include <utility>

#include "argus/errors.h"
#include "argus/json_parser.h"

namespace argus {

namespace {

const char* typeName(JsonValue::Type type)
{
    switch (type) {
    case JsonValue::Type::Null: return "null";
    case JsonValue::Type::Bool: return "логічне значення";
    case JsonValue::Type::Number: return "число";
    case JsonValue::Type::String: return "рядок";
    case JsonValue::Type::Array: return "масив";
    case JsonValue::Type::Object: return "об'єкт";
    }
    return "?";
}

// Рядок у лапках з екрануванням: лапки, зворотна скісна і керівні символи (код < 32).
void appendQuoted(std::string& out, const std::string& text)
{
    out += '"';
    for (const char c : text) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (static_cast<unsigned char>(c) < 0x20) {
                char escaped[8];
                std::snprintf(escaped, sizeof escaped, "\\u%04x", static_cast<unsigned>(c));
                out += escaped;
            } else {
                out += c; // UTF-8 (українські літери) пишемо як є — JSON це дозволяє
            }
        }
    }
    out += '"';
}

void appendNumber(std::string& out, double value)
{
    char buffer[32];
    // Цілі числа — без «.0»; решта — з точністю, достатньою, щоб прочитати те саме число назад.
    if (std::floor(value) == value && std::fabs(value) < 1e15)
        std::snprintf(buffer, sizeof buffer, "%.0f", value);
    else
        std::snprintf(buffer, sizeof buffer, "%.17g", value);
    out += buffer;
}

} // namespace

JsonValue::JsonValue(bool value)
    : type_(Type::Bool)
    , bool_(value)
{
}

JsonValue::JsonValue(double value)
    : type_(Type::Number)
    , number_(value)
{
    if (!std::isfinite(value))
        throw ValidationError("у JSON немає нескінченності й NaN");
}

JsonValue::JsonValue(int value)
    : JsonValue(static_cast<double>(value))
{
}

JsonValue::JsonValue(long long value)
    : JsonValue(static_cast<double>(value))
{
}

JsonValue::JsonValue(std::size_t value)
    : JsonValue(static_cast<double>(value))
{
}

JsonValue::JsonValue(std::string value)
    : type_(Type::String)
    , string_(std::move(value))
{
}

JsonValue::JsonValue(const char* value)
    : JsonValue(std::string(value))
{
}

JsonValue JsonValue::array()
{
    JsonValue value;
    value.type_ = Type::Array;
    return value;
}

JsonValue JsonValue::object()
{
    JsonValue value;
    value.type_ = Type::Object;
    return value;
}

void JsonValue::requireType(Type expected, const char* what) const
{
    if (type_ != expected)
        throw ValidationError(std::string("очікувалось ") + what + ", а знайдено " + typeName(type_));
}

bool JsonValue::asBool() const
{
    requireType(Type::Bool, "логічне значення");
    return bool_;
}

double JsonValue::asNumber() const
{
    requireType(Type::Number, "число");
    return number_;
}

const std::string& JsonValue::asString() const
{
    requireType(Type::String, "рядок");
    return string_;
}

void JsonValue::push(JsonValue value)
{
    requireType(Type::Array, "масив");
    items_.push_back(std::move(value));
}

const std::vector<JsonValue>& JsonValue::items() const
{
    requireType(Type::Array, "масив");
    return items_;
}

void JsonValue::set(const std::string& key, JsonValue value)
{
    requireType(Type::Object, "об'єкт");
    for (std::size_t i = 0; i < keys_.size(); ++i) {
        if (keys_[i] == key) {
            items_[i] = std::move(value);
            return;
        }
    }
    keys_.push_back(key);
    items_.push_back(std::move(value));
}

const JsonValue* JsonValue::find(const std::string& key) const
{
    requireType(Type::Object, "об'єкт");
    // Лінійний пошук: в об'єктах налаштувань і звітів кілька полів, хеш-таблиця тут зайва.
    for (std::size_t i = 0; i < keys_.size(); ++i) {
        if (keys_[i] == key)
            return &items_[i];
    }
    return nullptr;
}

const std::vector<std::string>& JsonValue::keys() const
{
    requireType(Type::Object, "об'єкт");
    return keys_;
}

std::string JsonValue::dump(int indent) const
{
    std::string out;
    dumpTo(out, indent, 0);
    out += '\n';
    return out;
}

void JsonValue::dumpTo(std::string& out, int indent, int level) const
{
    const auto newline = [&](int depth) {
        out += '\n';
        out.append(static_cast<std::size_t>(indent * depth), ' ');
    };

    switch (type_) {
    case Type::Null: out += "null"; break;
    case Type::Bool: out += bool_ ? "true" : "false"; break;
    case Type::Number: appendNumber(out, number_); break;
    case Type::String: appendQuoted(out, string_); break;
    case Type::Array:
        if (items_.empty()) {
            out += "[]";
            break;
        }
        out += '[';
        for (std::size_t i = 0; i < items_.size(); ++i) {
            newline(level + 1);
            items_[i].dumpTo(out, indent, level + 1); // рекурсія: елемент сам себе записує
            if (i + 1 < items_.size())
                out += ',';
        }
        newline(level);
        out += ']';
        break;
    case Type::Object:
        if (items_.empty()) {
            out += "{}";
            break;
        }
        out += '{';
        for (std::size_t i = 0; i < items_.size(); ++i) {
            newline(level + 1);
            appendQuoted(out, keys_[i]);
            out += ": ";
            items_[i].dumpTo(out, indent, level + 1);
            if (i + 1 < items_.size())
                out += ',';
        }
        newline(level);
        out += '}';
        break;
    }
}

JsonValue JsonValue::parse(const std::string& text, const std::string& source)
{
    return JsonParser(text, source).parse();
}

} // namespace argus
