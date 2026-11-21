#pragma once

#include <optional>
#include <string>
#include <vector>

#include "argus/evaluator.h"
#include "argus/labels.h"
#include "argus/rule_factory.h"
#include "argus/transaction_set.h"

namespace argus {

// What two rule settings find on the same data.
struct RuleSetComparison {
    std::size_t suspiciousA = 0;
    std::size_t suspiciousB = 0;
    std::size_t suspiciousBoth = 0;
    std::vector<std::string> onlyA; // transaction ids in time order
    std::vector<std::string> onlyB;
    std::optional<RuleQuality> qualityA; // all rules combined; only when labels are known
    std::optional<RuleQuality> qualityB;
};

RuleSetComparison compareRuleSets(
    const TransactionSet& data, const Labels* labels, const RuleSettings& a, const RuleSettings& b);

} // namespace argus
