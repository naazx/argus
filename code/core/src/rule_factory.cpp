#include "argus/rule_factory.h"

#include <memory>

#include "argus/composite_rule.h"
#include "argus/errors.h"

namespace argus {

namespace {

struct KindName {
    RuleNode::Kind kind;
    const char* name;
};

constexpr KindName kKindNames[] = {
    {RuleNode::Kind::Threshold, "threshold"},
    {RuleNode::Kind::Frequency, "frequency"},
    {RuleNode::Kind::Deviation, "deviation"},
    {RuleNode::Kind::Cycle, "cycle"},
    {RuleNode::Kind::MinAmount, "minAmount"},
    {RuleNode::Kind::AllOf, "all"},
    {RuleNode::Kind::AnyOf, "any"},
    {RuleNode::Kind::Weighted, "weighted"},
};

std::unique_ptr<Rule> build(const RuleNode& node, const RuleSettings& settings)
{
    switch (node.kind) {
    case RuleNode::Kind::Threshold: return std::make_unique<ThresholdRule>(settings.threshold);
    case RuleNode::Kind::Frequency: return std::make_unique<FrequencyRule>(settings.frequency);
    case RuleNode::Kind::Deviation: return std::make_unique<DeviationRule>(settings.deviation);
    case RuleNode::Kind::Cycle: return std::make_unique<CycleRule>(settings.cycle);
    case RuleNode::Kind::MinAmount:
        return std::make_unique<ThresholdRule>(ThresholdLimits{node.amount, node.amount, node.amount});
    case RuleNode::Kind::AllOf:
    case RuleNode::Kind::AnyOf:
    case RuleNode::Kind::Weighted: break;
    }

    if (node.name.empty())
        throw ValidationError("a composite rule needs a name");
    if (node.children.empty())
        throw ValidationError("composite rule '" + node.name + "' has no conditions");

    std::unique_ptr<CompositeRule> group;
    if (node.kind == RuleNode::Kind::AllOf)
        group = std::make_unique<AllOfRule>(node.name);
    else if (node.kind == RuleNode::Kind::AnyOf)
        group = std::make_unique<AnyOfRule>(node.name);
    else
        group = std::make_unique<WeightedRule>(node.name, node.threshold);
    for (const RuleNode& child : node.children)
        group->add(build(child, settings), child.weight);
    return group;
}

} // namespace

std::string formatRuleNodeKind(RuleNode::Kind kind)
{
    for (const KindName& entry : kKindNames)
        if (entry.kind == kind)
            return entry.name;
    return "unknown";
}

RuleNode::Kind parseRuleNodeKind(const std::string& text)
{
    for (const KindName& entry : kKindNames)
        if (text == entry.name)
            return entry.kind;
    throw ValidationError("unknown rule kind '" + text
        + "' (expected threshold, frequency, deviation, cycle, minAmount, all, any or weighted)");
}

RuleNode defaultCompositeRule()
{
    RuleNode minAmount;
    minAmount.kind = RuleNode::Kind::MinAmount;
    minAmount.amount = 2'000 * 100;

    RuleNode deviation;
    deviation.kind = RuleNode::Kind::Deviation;

    RuleNode rule;
    rule.kind = RuleNode::Kind::AllOf;
    rule.name = "Unusual large amount";
    rule.children = {deviation, minAmount};
    return rule;
}

Analyzer RuleFactory::create(const RuleSettings& settings) const
{
    Analyzer analyzer;
    if (settings.thresholdEnabled)
        analyzer.addRule(std::make_unique<ThresholdRule>(settings.threshold));
    if (settings.frequencyEnabled)
        analyzer.addRule(std::make_unique<FrequencyRule>(settings.frequency));
    if (settings.deviationEnabled)
        analyzer.addRule(std::make_unique<DeviationRule>(settings.deviation));
    if (settings.cycleEnabled)
        analyzer.addRule(std::make_unique<CycleRule>(settings.cycle));
    for (const RuleNode& composite : settings.composites) {
        if (!composite.isGroup())
            throw ValidationError("a top-level composite rule must be a group (all, any or weighted)");
        analyzer.addRule(build(composite, settings));
    }
    return analyzer;
}

} // namespace argus
