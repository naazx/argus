#pragma once

#include <filesystem>

#include "argus/json_value.h"
#include "argus/rule_factory.h"

namespace argus {

// Зберігає і читає RuleSettings у JSON-файлі, щоб набір правил можна було налаштувати раз
// і відкрити наступного разу (або передати іншому).
//
// Суми записуються рядками з копійками ("10000.00"), а не числами: дробове число JSON —
// це double, і 0.1 у ньому неточне, а гроші мають бути точними.
// Поля, яких у файлі немає, беруться зі стандартних налаштувань, тож старий файл
// читається і після того, як з'являться нові правила.
class RuleSettingsFile {
public:
    // Кидає FileError, якщо файл не записався.
    void save(const std::filesystem::path& file, const RuleSettings& settings) const;

    // Кидає FileError (немає файлу), ParseError (не JSON) або ValidationError
    // (поле не того типу чи некоректне значення).
    RuleSettings load(const std::filesystem::path& file) const;

    static JsonValue toJson(const RuleSettings& settings);
    static RuleSettings fromJson(const JsonValue& json);
};

} // namespace argus
