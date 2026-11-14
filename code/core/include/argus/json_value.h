#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace argus {

class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    JsonValue() = default;
    JsonValue(bool value);
    JsonValue(double value);
    JsonValue(int value);
    JsonValue(long long value);
    JsonValue(std::size_t value);
    JsonValue(std::string value);
    JsonValue(const char* value);

    static JsonValue array();
    static JsonValue object();

    Type type() const noexcept { return type_; }
    bool isNull() const noexcept { return type_ == Type::Null; }

    bool asBool() const;
    double asNumber() const;
    const std::string& asString() const;

    void push(JsonValue value);
    const std::vector<JsonValue>& items() const;

    void set(const std::string& key, JsonValue value);
    const JsonValue* find(const std::string& key) const;
    const std::vector<std::string>& keys() const;

    std::string dump(int indent = 2) const;

    static JsonValue parse(const std::string& text, const std::string& source = "JSON");

private:
    void requireType(Type expected, const char* what) const;
    void dumpTo(std::string& out, int indent, int level) const;

    Type type_ = Type::Null;
    bool bool_ = false;
    double number_ = 0.0;
    std::string string_;
    std::vector<JsonValue> items_;
    std::vector<std::string> keys_;
};

} // namespace argus
