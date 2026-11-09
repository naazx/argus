#include "argus/frequency_rule.h"

#include "argus/errors.h"

namespace argus {

void validateFrequencyLimits(const FrequencyLimits& limits)
{
    if (limits.maxCount == 0 || limits.window <= 0)
        throw ValidationError("кількість і вікно частотного правила мають бути додатними");
}

std::string describeFrequency(std::size_t count, const FrequencyLimits& limits)
{
    // «Операцій за 60 с: 4», а не «4 операцій»: так не треба узгоджувати відмінок з числом.
    return "операцій за " + std::to_string(limits.window) + " с: " + std::to_string(count)
        + ", допустимо не більше " + std::to_string(limits.maxCount);
}

double frequencyScore(std::size_t count, const FrequencyLimits& limits)
{
    // Удвічі більше за норму — максимальна підозра.
    return static_cast<double>(count) / (2.0 * static_cast<double>(limits.maxCount));
}

FrequencyRule::FrequencyRule(FrequencyLimits limits)
    : Rule("Частота")
    , limits_(limits)
{
    validateFrequencyLimits(limits_);
}

// history не потрібна: правило саме пам'ятає, що бачило. Тому параметр без назви.
std::optional<Finding> FrequencyRule::inspect(const Transaction& transaction, const TransactionHistory&)
{
    if (transaction.from().empty())
        return std::nullopt;

    std::deque<Timestamp>& window = windows_[transaction.from()];
    const Timestamp now = transaction.timestamp();
    while (!window.empty() && now - window.front() >= limits_.window)
        window.pop_front();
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
