#include "argus/composite_rule.h"

#include <algorithm>
#include <cstdio>
#include <utility>

#include "argus/errors.h"

namespace argus {

// ---------- CompositeRule ----------

CompositeRule::CompositeRule(std::string name)
    : Rule(std::move(name))
{
}

void CompositeRule::add(std::unique_ptr<Rule> child, double weight)
{
    if (!child)
        throw ValidationError("правило «" + name() + "»: порожнє вкладене правило");
    if (weight <= 0.0)
        throw ValidationError("правило «" + name() + "»: вага має бути додатною");
    children_.push_back({std::move(child), weight});
}

std::optional<Finding> CompositeRule::inspect(const Transaction& transaction, const TransactionHistory& history)
{
    if (children_.empty())
        return std::nullopt;

    // Питаємо ВСІХ дітей, навіть коли відповідь уже зрозуміла (для І вистачило б першого «ні»).
    // Правила з пам'яттю (частота, відхилення) мають побачити кожну транзакцію, інакше їхні
    // вікна й статистика розійдуться з реальністю.
    std::vector<ChildResult> results;
    results.reserve(children_.size());
    for (const Child& child : children_)
        results.push_back({child.weight, child.rule->inspect(transaction, history)});
    return combine(transaction, results);
}

void CompositeRule::reset()
{
    for (const Child& child : children_)
        child.rule->reset();
}

std::string CompositeRule::joinReasons(const std::vector<ChildResult>& results)
{
    std::string text;
    for (const ChildResult& result : results) {
        if (!result.finding)
            continue;
        if (!text.empty())
            text += "; ";
        text += result.finding->ruleName + ": " + result.finding->reason;
    }
    return text;
}

// ---------- AllOfRule ----------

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
    return makeFinding(transaction, score, joinReasons(results));
}

// ---------- AnyOfRule ----------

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
    return makeFinding(transaction, *score, joinReasons(results));
}

// ---------- WeightedRule ----------

WeightedRule::WeightedRule(std::string name, double threshold)
    : CompositeRule(std::move(name))
    , threshold_(threshold)
{
    if (threshold_ <= 0.0 || threshold_ > 1.0)
        throw ValidationError("поріг зваженого правила має бути в (0, 1]");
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

    char prefix[64];
    std::snprintf(prefix, sizeof prefix, "зважена оцінка %.2f (поріг %.2f) — ", score, threshold_);
    return makeFinding(transaction, score, prefix + joinReasons(results));
}

} // namespace argus
