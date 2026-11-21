#pragma once

#include "argus/analyzer.h"
#include "argus/cycle_rule.h"
#include "argus/deviation_rule.h"
#include "argus/frequency_rule.h"
#include "argus/threshold_rule.h"

#include <string>
#include <vector>

namespace argus {

// A node of a composite rule built by the user: either a condition (a simple rule) or a group of nodes.
struct RuleNode {
    enum class Kind { Threshold, Frequency, Deviation, Cycle, MinAmount, AllOf, AnyOf, Weighted };

    Kind kind = Kind::AllOf;
    std::string name;            // groups only; a top-level group is a rule with this name
    double weight = 1.0;         // weight inside a weighted group
    double threshold = 0.5;      // Weighted only, in (0, 1]
    Cents amount = 0;            // MinAmount only
    std::vector<RuleNode> children;

    bool isGroup() const noexcept { return kind == Kind::AllOf || kind == Kind::AnyOf || kind == Kind::Weighted; }
};

std::string formatRuleNodeKind(RuleNode::Kind kind);
// "threshold", "frequency", "deviation", "cycle", "minAmount", "all", "any", "weighted"
RuleNode::Kind parseRuleNodeKind(const std::string& text);

// The composite rule Argus starts with: deviation AND an amount of at least 2 000.
RuleNode defaultCompositeRule();

struct RuleSettings {
    bool thresholdEnabled = true;
    ThresholdLimits threshold{10'000 * 100, 100'000 * 100, 100'000 * 100};

    bool frequencyEnabled = true;
    FrequencyLimits frequency{3, 60};

    bool deviationEnabled = true;
    DeviationLimits deviation{3.0, 3};

    bool cycleEnabled = true;
    CycleLimits cycle{5, 6 * 3'600};

    std::vector<RuleNode> composites{defaultCompositeRule()};
};

class RuleFactory {
public:
    Analyzer create(const RuleSettings& settings) const;
};

} // namespace argus
