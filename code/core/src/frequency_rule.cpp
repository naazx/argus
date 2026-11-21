#include "argus/frequency_rule.h"

#include "argus/errors.h"

namespace argus {

void validateFrequencyLimits(const FrequencyLimits& limits)
{
    if (limits.maxCount == 0 || limits.window <= 0)
        throw ValidationError("frequency rule count and window must be positive");
}

std::string describeFrequency(std::size_t count, const FrequencyLimits& limits)
{
    return std::to_string(count) + " transactions in " + std::to_string(limits.window)
        + " s, allowed at most " + std::to_string(limits.maxCount);
}

double frequencyScore(std::size_t count, const FrequencyLimits& limits)
{
    return static_cast<double>(count) / (2.0 * static_cast<double>(limits.maxCount));
}

FrequencyRule::FrequencyRule(FrequencyLimits limits)
    : Rule("Frequency")
    , limits_(limits)
{
    validateFrequencyLimits(limits_);
}

std::optional<Finding> FrequencyRule::inspect(const Transaction& transaction, const TransactionHistory&)
{
    if (transaction.from().empty())
        return std::nullopt;

    std::deque<Timestamp>& window = windows_[transaction.from()];
    const Timestamp now = transaction.timestamp();
    while (!window.empty() && now - window.front() >= limits_.window)
        window.pop_front(); // fell out of the old edge of the window
    window.push_back(now);

    const std::size_t count = window.size();
    if (count <= limits_.maxCount)
        return std::nullopt;
    return makeFinding(transaction, frequencyScore(count, limits_), describeFrequency(count, limits_));
}

void FrequencyRule::reset()
{
    windows_.clear();
}

} // namespace argus
