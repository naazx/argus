#include "argus/composite_rule.h"

#include <algorithm>
#include <cstdio>
#include <utility>

#include "argus/errors.h"

namespace argus {

CompositeRule::CompositeRule(std::string name)
    : Rule(std::move(name))
{
}

void CompositeRule::add(std::unique_ptr<Rule> child, double weight)
{
    if (!child)
        throw ValidationError("rule '" + name() + "': empty child rule");
    if (weight <= 0.0)
        throw ValidationError("rule '" + name() + "': weight must be positive");
    children_.push_back({std::move(child), weight});
}

std::optional<Finding> CompositeRule::inspect(const Transaction& transaction, const TransactionHistory& history)
{
    if (children_.empty())
        return std::nullopt;

    std::vector<ChildResult> results;
    results.reserve(children_.size());
    // ask every child even when the answer is already clear: they must update their memory
    for (const Child& child : children_)
        results.push_back({child.weight, child.rule->inspect(transaction, history)});
    return combine(transaction, results);
}

void CompositeRule::reset()
{
    for (const Child& child : children_)
        child.rule->reset();
}

std::vector<Finding> CompositeRule::firedParts(const std::vector<ChildResult>& results)
{
    std::vector<Finding> parts;
    for (const ChildResult& result : results)
        if (result.finding)
            parts.push_back(*result.finding);
    return parts;
}

AllOfRule::AllOfRule(std::string name)
    : CompositeRule(std::move(name))
{
}

std::optional<Finding> AllOfRule::combine(const Transaction& transaction, const std::vector<ChildResult>& results) const
{
    double score = 1.0;
    for (const ChildResult& result : results) {
        if (!result.finding)
            return std::nullopt;
        score = std::min(score, result.finding->score);
    }
    return makeFinding(transaction, score, ReasonCode::AllOf, {}, firedParts(results));
}

AnyOfRule::AnyOfRule(std::string name)
    : CompositeRule(std::move(name))
{
}

std::optional<Finding> AnyOfRule::combine(const Transaction& transaction, const std::vector<ChildResult>& results) const
{
    std::optional<double> score;
    for (const ChildResult& result : results) {
        if (result.finding)
            score = std::max(score.value_or(0.0), result.finding->score);
    }
    if (!score)
        return std::nullopt;
    return makeFinding(transaction, *score, ReasonCode::AnyOf, {}, firedParts(results));
}

WeightedRule::WeightedRule(std::string name, double threshold)
    : CompositeRule(std::move(name))
    , threshold_(threshold)
{
    if (threshold_ <= 0.0 || threshold_ > 1.0)
        throw ValidationError("weighted rule threshold must be in (0, 1]");
}

std::optional<Finding> WeightedRule::combine(const Transaction& transaction, const std::vector<ChildResult>& results) const
{
    double total = 0.0;
    double sum = 0.0;
    for (const ChildResult& result : results) {
        total += result.weight;
        if (result.finding)
            sum += result.weight * result.finding->score;
    }
    const double score = sum / total;
    if (score < threshold_)
        return std::nullopt;

    char values[2][16];
    std::snprintf(values[0], sizeof values[0], "%.2f", score);
    std::snprintf(values[1], sizeof values[1], "%.2f", threshold_);
    return makeFinding(transaction, score, ReasonCode::Weighted, {values[0], values[1]}, firedParts(results));
}

} // namespace argus
