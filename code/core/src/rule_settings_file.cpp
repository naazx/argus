#include "argus/rule_settings_file.h"

#include <cmath>
#include <fstream>
#include <iterator>
#include <limits>
#include <string>

#include "argus/errors.h"
#include "argus/money.h"

namespace argus {

namespace {

// Допоміжні функції читання одного поля об'єкта. Якщо поля немає — лишаємо значення як є
// (стандартне), якщо є, але не того типу чи поза межами — ValidationError з назвою поля.
const JsonValue* field(const JsonValue& object, const std::string& section, const std::string& key)
{
    if (object.type() != JsonValue::Type::Object)
        throw ValidationError("розділ «" + section + "» має бути об'єктом");
    return object.find(key);
}

void readBool(const JsonValue& object, const std::string& section, const std::string& key, bool& target)
{
    if (const JsonValue* value = field(object, section, key)) {
        if (value->type() != JsonValue::Type::Bool)
            throw ValidationError(section + "." + key + ": очікувалось true або false");
        target = value->asBool();
    }
}

void readDouble(const JsonValue& object, const std::string& section, const std::string& key, double& target)
{
    if (const JsonValue* value = field(object, section, key)) {
        if (value->type() != JsonValue::Type::Number)
            throw ValidationError(section + "." + key + ": очікувалось число");
        target = value->asNumber();
    }
}

// Ціле невід'ємне: число JSON — double, тож перевіряємо, що дробової частини немає.
template <typename Integer>
void readInteger(const JsonValue& object, const std::string& section, const std::string& key, Integer& target)
{
    const JsonValue* value = field(object, section, key);
    if (value == nullptr)
        return;
    if (value->type() != JsonValue::Type::Number)
        throw ValidationError(section + "." + key + ": очікувалось число");
    const double number = value->asNumber();
    if (number < 0 || std::floor(number) != number || number > static_cast<double>(std::numeric_limits<Integer>::max()))
        throw ValidationError(section + "." + key + ": очікувалось невід'ємне ціле число");
    target = static_cast<Integer>(number);
}

void readMoney(const JsonValue& object, const std::string& section, const std::string& key, Cents& target)
{
    if (const JsonValue* value = field(object, section, key)) {
        if (value->type() != JsonValue::Type::String)
            throw ValidationError(section + "." + key + ": суму треба писати рядком, наприклад \"10000.00\"");
        target = parseMoney(value->asString());
    }
}

// Розділ правила: якщо його немає у файлі, повертаємо порожній об'єкт — усі поля стандартні.
const JsonValue& section(const JsonValue& root, const std::string& name)
{
    static const JsonValue kEmpty = JsonValue::object();
    const JsonValue* value = root.find(name);
    return value != nullptr ? *value : kEmpty;
}

} // namespace

JsonValue RuleSettingsFile::toJson(const RuleSettings& s)
{
    JsonValue threshold = JsonValue::object();
    threshold.set("enabled", s.thresholdEnabled);
    threshold.set("personal", formatMoney(s.threshold.personal));
    threshold.set("business", formatMoney(s.threshold.business));
    threshold.set("merchant", formatMoney(s.threshold.merchant));

    JsonValue frequency = JsonValue::object();
    frequency.set("enabled", s.frequencyEnabled);
    frequency.set("maxCount", s.frequency.maxCount);
    frequency.set("windowSeconds", static_cast<long long>(s.frequency.window));

    JsonValue deviation = JsonValue::object();
    deviation.set("enabled", s.deviationEnabled);
    deviation.set("maxZScore", s.deviation.maxZScore);
    deviation.set("minHistory", s.deviation.minHistory);

    JsonValue cycle = JsonValue::object();
    cycle.set("enabled", s.cycleEnabled);
    cycle.set("maxLength", s.cycle.maxLength);
    cycle.set("windowSeconds", static_cast<long long>(s.cycle.window));

    JsonValue combined = JsonValue::object();
    combined.set("enabled", s.combinedEnabled);
    combined.set("minAmount", formatMoney(s.combinedMinAmount));

    JsonValue root = JsonValue::object();
    root.set("threshold", threshold);
    root.set("frequency", frequency);
    root.set("deviation", deviation);
    root.set("cycle", cycle);
    root.set("unusualLargeAmount", combined);
    return root;
}

RuleSettings RuleSettingsFile::fromJson(const JsonValue& root)
{
    if (root.type() != JsonValue::Type::Object)
        throw ValidationError("файл налаштувань має містити об'єкт { … }");

    RuleSettings s; // стандартні значення; далі перезаписуємо те, що є у файлі

    const JsonValue& threshold = section(root, "threshold");
    readBool(threshold, "threshold", "enabled", s.thresholdEnabled);
    readMoney(threshold, "threshold", "personal", s.threshold.personal);
    readMoney(threshold, "threshold", "business", s.threshold.business);
    readMoney(threshold, "threshold", "merchant", s.threshold.merchant);

    const JsonValue& frequency = section(root, "frequency");
    readBool(frequency, "frequency", "enabled", s.frequencyEnabled);
    readInteger(frequency, "frequency", "maxCount", s.frequency.maxCount);
    readInteger(frequency, "frequency", "windowSeconds", s.frequency.window);

    const JsonValue& deviation = section(root, "deviation");
    readBool(deviation, "deviation", "enabled", s.deviationEnabled);
    readDouble(deviation, "deviation", "maxZScore", s.deviation.maxZScore);
    readInteger(deviation, "deviation", "minHistory", s.deviation.minHistory);

    const JsonValue& cycle = section(root, "cycle");
    readBool(cycle, "cycle", "enabled", s.cycleEnabled);
    readInteger(cycle, "cycle", "maxLength", s.cycle.maxLength);
    readInteger(cycle, "cycle", "windowSeconds", s.cycle.window);

    const JsonValue& combined = section(root, "unusualLargeAmount");
    readBool(combined, "unusualLargeAmount", "enabled", s.combinedEnabled);
    readMoney(combined, "unusualLargeAmount", "minAmount", s.combinedMinAmount);

    // Зміст значень (ліміт > 0, коло ≥ 3 тощо) перевіряють конструктори правил: збираємо
    // аналізатор просто для перевірки, щоб некоректний файл не дійшов до вікна.
    RuleFactory().create(s);
    return s;
}

void RuleSettingsFile::save(const std::filesystem::path& file, const RuleSettings& settings) const
{
    std::ofstream output(file, std::ios::binary);
    if (!output.is_open())
        throw FileError(file.string(), "не вдалося створити файл для запису");
    output << toJson(settings).dump();
    output.flush();
    if (!output.good())
        throw FileError(file.string(), "помилка запису");
}

RuleSettings RuleSettingsFile::load(const std::filesystem::path& file) const
{
    std::ifstream input(file, std::ios::binary);
    if (!input.is_open())
        throw FileError(file.string(), std::filesystem::exists(file) ? "немає доступу" : "файл не знайдено");
    // Увесь файл у рядок: istreambuf_iterator читає потік до кінця.
    const std::string text((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    return fromJson(JsonValue::parse(text, file.filename().string()));
}

} // namespace argus
