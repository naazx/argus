#include "argus/naive_frequency_rule.h"

namespace argus {

NaiveFrequencyRule::NaiveFrequencyRule(FrequencyLimits limits)
    : Rule("Частота (наївна)")
    , limits_(limits)
{
    validateFrequencyLimits(limits_);
}

std::optional<Finding> NaiveFrequencyRule::inspect(const Transaction& transaction, const TransactionHistory& history)
{
    if (transaction.from().empty())
        return std::nullopt;

    // Навмисно без жодних оптимізацій: проходимо всю історію рахунку від початку.
    std::size_t count = 1; // сама поточна операція
    for (const Transaction* previous : history.outgoing(transaction.from())) {
        if (transaction.timestamp() - previous->timestamp() < limits_.window)
            ++count;
    }

    if (count <= limits_.maxCount)
        return std::nullopt;
    return makeFinding(transaction, frequencyScore(count, limits_), describeFrequency(count, limits_));
}

} // namespace argus
