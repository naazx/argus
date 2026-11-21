#include "argus/naive_frequency_rule.h"

namespace argus {

NaiveFrequencyRule::NaiveFrequencyRule(FrequencyLimits limits)
    : Rule("Frequency (naive)")
    , limits_(limits)
{
    validateFrequencyLimits(limits_);
}

std::optional<Finding> NaiveFrequencyRule::inspect(const Transaction& transaction, const TransactionHistory& history)
{
    if (transaction.from().empty())
        return std::nullopt;

    std::size_t count = 1;
    // scans the whole account history each time: O(k) per transaction, O(n²) overall
    for (const Transaction* previous : history.outgoing(transaction.from())) {
        if (transaction.timestamp() - previous->timestamp() < limits_.window)
            ++count;
    }

    if (count <= limits_.maxCount)
        return std::nullopt;
    return makeFinding(transaction, frequencyScore(count, limits_), ReasonCode::Frequency, frequencyArgs(count, limits_));
}

} // namespace argus
