#pragma once

#include <filesystem>

#include "argus/json_value.h"
#include "argus/rule_factory.h"

namespace argus {

class RuleSettingsFile {
public:
    void save(const std::filesystem::path& file, const RuleSettings& settings) const;

    RuleSettings load(const std::filesystem::path& file) const;

    static JsonValue toJson(const RuleSettings& settings);
    static RuleSettings fromJson(const JsonValue& json);
};

} // namespace argus
