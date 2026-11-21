#include "argus/threshold_rule.h"

#include "argus/errors.h"
#include "argus/money.h"

namespace argus {

ThresholdRule::ThresholdRule(ThresholdLimits limits)
    : Rule("Threshold")
    , limits_(limits)
{
    if (limits_.personal <= 0 || limits_.business <= 0 || limits_.merchant <= 0)
        throw ValidationError("threshold rule limits must be positive");
}

std::optional<Finding> ThresholdRule::inspect(const Transaction& transaction, const TransactionHistory& history)
{
    if (transaction.from().empty())
        return std::nullopt;

    const Account* sender = history.findAccount(transaction.from());
    if (sender == nullptr)
        return std::nullopt;

    const Cents limit = limitFor(sender->kind());
    if (transaction.amount() <= limit)
        return std::nullopt;

    const double score = static_cast<double>(transaction.amount()) / (2.0 * static_cast<double>(limit));
    return makeFinding(transaction, score,
        "amount " + formatMoney(transaction.amount()) + " exceeds the limit " + formatMoney(limit) + " for a "
            + formatAccountKind(sender->kind()) + " account");
}

Cents ThresholdRule::limitFor(AccountKind kind) const
{
    switch (kind) {
    case AccountKind::Personal: return limits_.personal;
    case AccountKind::Business: return limits_.business;
    case AccountKind::Merchant: return limits_.merchant;
    }
    return limits_.personal;
}

} // namespace argus
