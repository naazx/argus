#include "argus/rule_set_comparison.h"

namespace argus {

namespace {

std::optional<RuleQuality> combinedQuality(const Report& report, const Labels* labels)
{
    if (labels == nullptr)
        return std::nullopt;
    for (RuleQuality& quality : Evaluator().evaluate(report, *labels))
        if (quality.ruleName == Evaluator::kAllRules)
            return quality;
    return std::nullopt;
}

} // namespace

RuleSetComparison compareRuleSets(
    const TransactionSet& data, const Labels* labels, const RuleSettings& a, const RuleSettings& b)
{
    const Report reportA = RuleFactory().create(a).run(data);
    const Report reportB = RuleFactory().create(b).run(data);

    RuleSetComparison result;
    result.suspiciousA = reportA.suspiciousCount();
    result.suspiciousB = reportB.suspiciousCount();
    for (const Transaction& transaction : data.transactions()) {
        const bool inA = reportA.isSuspicious(transaction.id());
        const bool inB = reportB.isSuspicious(transaction.id());
        if (inA && inB)
            ++result.suspiciousBoth;
        else if (inA)
            result.onlyA.push_back(transaction.id());
        else if (inB)
            result.onlyB.push_back(transaction.id());
    }
    result.qualityA = combinedQuality(reportA, labels);
    result.qualityB = combinedQuality(reportB, labels);
    return result;
}

} // namespace argus
