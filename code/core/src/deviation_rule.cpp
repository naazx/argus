#include "argus/deviation_rule.h"

#include <cmath>
#include <cstdio>

#include "argus/errors.h"
#include "argus/money.h"

namespace argus {

namespace {

std::string formatDecimal(double value)
{
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%.1f", value);
    return buffer;
}

} // namespace

// Welford's algorithm: mean and variance in one pass
void DeviationRule::RunningStats::add(double value)
{
    ++count_;
    const double delta = value - mean_;
    mean_ += delta / static_cast<double>(count_);
    m2_ += delta * (value - mean_);
}

double DeviationRule::RunningStats::standardDeviation() const
{
    return count_ == 0 ? 0.0 : std::sqrt(m2_ / static_cast<double>(count_));
}

DeviationRule::DeviationRule(DeviationLimits limits)
    : Rule("Deviation")
    , limits_(limits)
{
    if (limits_.maxZScore <= 0.0 || limits_.minHistory < 2)
        throw ValidationError("the deviation rule needs a z threshold > 0 and at least 2 transactions of history");
}

std::optional<Finding> DeviationRule::inspect(const Transaction& transaction, const TransactionHistory&)
{
    if (transaction.from().empty())
        return std::nullopt;

    const std::string type = limits_.perType ? formatTransactionType(transaction.type()) : "transaction";
    RunningStats& stats = stats_[transaction.from() + '\n' + type];
    const auto amount = static_cast<double>(transaction.amount());

    std::optional<Finding> finding;
    const double deviation = stats.standardDeviation();
    // σ = 0 (all amounts equal): z is undefined, do not fire
    if (stats.count() >= limits_.minHistory && deviation > 0.0) {
        const double z = (amount - stats.mean()) / deviation;
        if (z > limits_.maxZScore) {
            const auto mean = static_cast<Cents>(std::llround(stats.mean()));
            finding = makeFinding(transaction, z / (2.0 * limits_.maxZScore), ReasonCode::Deviation,
                {formatMoney(transaction.amount()), formatDecimal(z), formatMoney(mean), type,
                    formatDecimal(limits_.maxZScore)});
        }
    }
    stats.add(amount);
    return finding;
}

void DeviationRule::reset()
{
    stats_.clear();
}

} // namespace argus
