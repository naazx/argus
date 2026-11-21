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

const JsonValue* field(const JsonValue& object, const std::string& section, const std::string& key)
{
    if (object.type() != JsonValue::Type::Object)
        throw ValidationError("section '" + section + "' must be an object");
    return object.find(key);
}

void readBool(const JsonValue& object, const std::string& section, const std::string& key, bool& target)
{
    if (const JsonValue* value = field(object, section, key)) {
        if (value->type() != JsonValue::Type::Bool)
            throw ValidationError(section + "." + key + ": expected true or false");
        target = value->asBool();
    }
}

void readDouble(const JsonValue& object, const std::string& section, const std::string& key, double& target)
{
    if (const JsonValue* value = field(object, section, key)) {
        if (value->type() != JsonValue::Type::Number)
            throw ValidationError(section + "." + key + ": expected a number");
        target = value->asNumber();
    }
}

template <typename Integer>
void readInteger(const JsonValue& object, const std::string& section, const std::string& key, Integer& target)
{
    const JsonValue* value = field(object, section, key);
    if (value == nullptr)
        return;
    if (value->type() != JsonValue::Type::Number)
        throw ValidationError(section + "." + key + ": expected a number");
    const double number = value->asNumber();
    if (number < 0 || std::floor(number) != number || number > static_cast<double>(std::numeric_limits<Integer>::max()))
        throw ValidationError(section + "." + key + ": expected a non-negative integer");
    target = static_cast<Integer>(number);
}

void readMoney(const JsonValue& object, const std::string& section, const std::string& key, Cents& target)
{
    if (const JsonValue* value = field(object, section, key)) {
        if (value->type() != JsonValue::Type::String)
            throw ValidationError(section + "." + key + ": write the amount as a string, for example \"10000.00\"");
        target = parseMoney(value->asString());
    }
}

const JsonValue& section(const JsonValue& root, const std::string& name)
{
    static const JsonValue kEmpty = JsonValue::object();
    const JsonValue* value = root.find(name);
    return value != nullptr ? *value : kEmpty;
}

JsonValue nodeToJson(const RuleNode& node)
{
    JsonValue json = JsonValue::object();
    json.set("kind", formatRuleNodeKind(node.kind));
    if (node.isGroup())
        json.set("name", node.name);
    if (node.weight != 1.0)
        json.set("weight", node.weight);
    if (node.kind == RuleNode::Kind::Weighted)
        json.set("threshold", node.threshold);
    if (node.kind == RuleNode::Kind::MinAmount)
        json.set("amount", formatMoney(node.amount));
    if (node.isGroup()) {
        JsonValue children = JsonValue::array();
        for (const RuleNode& child : node.children)
            children.push(nodeToJson(child));
        json.set("children", children);
    }
    return json;
}

RuleNode nodeFromJson(const JsonValue& json, const std::string& path)
{
    if (json.type() != JsonValue::Type::Object)
        throw ValidationError(path + " must be an object");
    const JsonValue* kind = json.find("kind");
    if (kind == nullptr || kind->type() != JsonValue::Type::String)
        throw ValidationError(path + ".kind: expected a string");

    RuleNode node;
    node.kind = parseRuleNodeKind(kind->asString());
    if (const JsonValue* name = json.find("name"); name != nullptr && name->type() == JsonValue::Type::String)
        node.name = name->asString();
    readDouble(json, path, "weight", node.weight);
    readDouble(json, path, "threshold", node.threshold);
    readMoney(json, path, "amount", node.amount);
    if (const JsonValue* children = json.find("children"); children != nullptr) {
        if (children->type() != JsonValue::Type::Array)
            throw ValidationError(path + ".children: expected an array");
        for (std::size_t i = 0; i < children->items().size(); ++i)
            node.children.push_back(nodeFromJson(children->items()[i], path + ".children[" + std::to_string(i) + "]"));
    }
    return node;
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
    deviation.set("perType", s.deviation.perType);

    JsonValue cycle = JsonValue::object();
    cycle.set("enabled", s.cycleEnabled);
    cycle.set("maxLength", s.cycle.maxLength);
    cycle.set("windowSeconds", static_cast<long long>(s.cycle.window));

    JsonValue composites = JsonValue::array();
    for (const RuleNode& composite : s.composites)
        composites.push(nodeToJson(composite));

    JsonValue root = JsonValue::object();
    root.set("threshold", threshold);
    root.set("frequency", frequency);
    root.set("deviation", deviation);
    root.set("cycle", cycle);
    root.set("composites", composites);
    return root;
}

RuleSettings RuleSettingsFile::fromJson(const JsonValue& root)
{
    if (root.type() != JsonValue::Type::Object)
        throw ValidationError("the settings file must contain an object { … }");

    RuleSettings s;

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
    readBool(deviation, "deviation", "perType", s.deviation.perType);

    const JsonValue& cycle = section(root, "cycle");
    readBool(cycle, "cycle", "enabled", s.cycleEnabled);
    readInteger(cycle, "cycle", "maxLength", s.cycle.maxLength);
    readInteger(cycle, "cycle", "windowSeconds", s.cycle.window);

    if (const JsonValue* composites = root.find("composites"); composites != nullptr) {
        if (composites->type() != JsonValue::Type::Array)
            throw ValidationError("composites: expected an array");
        s.composites.clear();
        for (std::size_t i = 0; i < composites->items().size(); ++i)
            s.composites.push_back(nodeFromJson(composites->items()[i], "composites[" + std::to_string(i) + "]"));
    } else if (const JsonValue* legacy = root.find("unusualLargeAmount"); legacy != nullptr) {
        // files from version 1.0 had one fixed composite rule
        bool enabled = true;
        readBool(*legacy, "unusualLargeAmount", "enabled", enabled);
        readMoney(*legacy, "unusualLargeAmount", "minAmount", s.composites.front().children.back().amount);
        if (!enabled)
            s.composites.clear();
    }

    RuleFactory().create(s);
    return s;
}

void RuleSettingsFile::save(const std::filesystem::path& file, const RuleSettings& settings) const
{
    std::ofstream output(file, std::ios::binary);
    if (!output.is_open())
        throw FileError(file.string(), "cannot create the file for writing");
    output << toJson(settings).dump();
    output.flush();
    if (!output.good())
        throw FileError(file.string(), "write error");
}

RuleSettings RuleSettingsFile::load(const std::filesystem::path& file) const
{
    std::ifstream input(file, std::ios::binary);
    if (!input.is_open())
        throw FileError(file.string(), std::filesystem::exists(file) ? "permission denied" : "file not found");
    const std::string text((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    return fromJson(JsonValue::parse(text, file.filename().string()));
}

} // namespace argus
