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

void DeviationRule::RunningStats::add(double value)
{
    // Велфорд: середнє зсувається на частку відхилення, а m2 накопичує добуток відхилень
    // від старого й нового середнього. Так немає віднімання великих близьких чисел, як у
    // «шкільній» формулі Σx² − n·mean², і похибка не росте.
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
    : Rule("Відхилення")
    , limits_(limits)
{
    if (limits_.maxZScore <= 0.0 || limits_.minHistory < 2)
        throw ValidationError("для правила відхилення потрібні поріг z > 0 і щонайменше 2 операції історії");
}

std::optional<Finding> DeviationRule::inspect(const Transaction& transaction, const TransactionHistory&)
{
    if (transaction.from().empty())
        return std::nullopt;

    RunningStats& stats = stats_[transaction.from()];
    const auto amount = static_cast<double>(transaction.amount());

    // Спершу оцінюємо за минулими сумами, потім додаємо поточну: правило не бачить
    // операцію у власній статистиці, коли її перевіряє.
    std::optional<Finding> finding;
    const double deviation = stats.standardDeviation();
    if (stats.count() >= limits_.minHistory && deviation > 0.0) {
        const double z = (amount - stats.mean()) / deviation;
        if (z > limits_.maxZScore) {
            const auto mean = static_cast<Cents>(std::llround(stats.mean()));
            finding = makeFinding(transaction, z / (2.0 * limits_.maxZScore),
                "сума " + formatMoney(transaction.amount()) + " на " + formatDecimal(z)
                    + " стандартних відхилень вища за звичну " + formatMoney(mean) + " (допустимо до "
                    + formatDecimal(limits_.maxZScore) + ")");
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
