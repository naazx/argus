#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace argus {

// Одне значення JSON: null, логічне, число, рядок, масив або об'єкт.
// Власна реалізація, бо ядро не залежить ні від Qt, ні від сторонніх бібліотек.
//
// Тип зберігається в полі type_, а значення — у полі для цього типу (решта порожні).
// Масив і об'єкт містять інші JsonValue, тож значення утворюють дерево.
class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    JsonValue() = default; // null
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

    // Кидають ValidationError, якщо тип не той.
    bool asBool() const;
    double asNumber() const;
    const std::string& asString() const;

    // Масив. push кидає ValidationError, якщо це не масив.
    void push(JsonValue value);
    const std::vector<JsonValue>& items() const;

    // Об'єкт: поля зберігають порядок додавання, тож записаний файл читається так, як його склали.
    // set замінює наявне поле з тим самим ключем. Кидають ValidationError, якщо це не об'єкт.
    void set(const std::string& key, JsonValue value);
    const JsonValue* find(const std::string& key) const; // nullptr, якщо поля немає
    const std::vector<std::string>& keys() const;

    // Текст JSON з відступами (indent пробілів на рівень).
    std::string dump(int indent = 2) const;

    // Розбирає текст. Кидає ParseError з номером рядка і стовпчика, якщо текст не є JSON.
    // source — назва для повідомлення про помилку (наприклад, ім'я файлу).
    static JsonValue parse(const std::string& text, const std::string& source = "JSON");

private:
    void requireType(Type expected, const char* what) const;
    void dumpTo(std::string& out, int indent, int level) const;

    Type type_ = Type::Null;
    bool bool_ = false;
    double number_ = 0.0;
    std::string string_;
    std::vector<JsonValue> items_;     // елементи масиву або значення полів об'єкта
    std::vector<std::string> keys_;    // ключі об'єкта; keys_[i] відповідає items_[i]
};

} // namespace argus
