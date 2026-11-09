#include "argus/evaluator.h"

#include <map>
#include <unordered_set>

namespace argus {

namespace {

// Частка без ділення на нуль: якщо знаменник 0, рахувати нічого — повертаємо 0.
double ratio(std::size_t part, std::size_t whole)
{
    return whole == 0 ? 0.0 : static_cast<double>(part) / static_cast<double>(whole);
}

RuleQuality measure(const std::string& ruleName, const std::unordered_set<std::string>& flagged, const Labels& labels)
{
    RuleQuality quality;
    quality.ruleName = ruleName;
    for (const std::string& id : flagged) {
        if (labels.isFraud(id))
            ++quality.truePositives;
        else
            ++quality.falsePositives;
    }
    quality.falseNegatives = labels.count() - quality.truePositives;
    return quality;
}

} // namespace

double RuleQuality::precision() const
{
    return ratio(truePositives, truePositives + falsePositives);
}

double RuleQuality::recall() const
{
    return ratio(truePositives, truePositives + falseNegatives);
}

double RuleQuality::f1() const
{
    const double p = precision();
    const double r = recall();
    return p + r == 0.0 ? 0.0 : 2.0 * p * r / (p + r);
}

std::vector<RuleQuality> Evaluator::evaluate(const Report& report, const Labels& labels) const
{
    // Для кожного правила — множина транзакцій, на яких воно спрацювало.
    std::map<std::string, std::unordered_set<std::string>> flaggedByRule;
    std::unordered_set<std::string> flaggedByAny;
    for (const Finding& finding : report.findings()) {
        flaggedByRule[finding.ruleName].insert(finding.transactionId);
        flaggedByAny.insert(finding.transactionId);
    }

    std::vector<RuleQuality> result;
    for (const std::string& rule : report.ruleNames())
        result.push_back(measure(rule, flaggedByRule[rule], labels));
    result.push_back(measure(kAllRules, flaggedByAny, labels));
    return result;
}

std::vector<ScenarioCoverage> Evaluator::coverage(const Report& report, const Labels& labels) const
{
    std::map<std::string, ScenarioCoverage> byScenario; // map — щоб сценарії йшли за алфавітом
    for (const auto& [id, scenario] : labels.all()) {
        ScenarioCoverage& entry = byScenario[scenario];
        entry.scenario = scenario;
        ++entry.total;
        if (report.isSuspicious(id))
            ++entry.caught;
    }

    std::vector<ScenarioCoverage> result;
    for (const auto& entry : byScenario)
        result.push_back(entry.second);
    return result;
}

} // namespace argus
