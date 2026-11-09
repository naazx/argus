#include "argus/threshold_rule.h"

#include "argus/errors.h"
#include "argus/money.h"

namespace argus {

ThresholdRule::ThresholdRule(ThresholdLimits limits)
    : Rule("Поріг")
    , limits_(limits)
{
    if (limits_.personal <= 0 || limits_.business <= 0 || limits_.merchant <= 0)
        throw ValidationError("ліміти правила порогу мають бути додатними");
}

std::optional<Finding> ThresholdRule::inspect(const Transaction& transaction, const TransactionHistory& history)
{
    if (transaction.from().empty())
        return std::nullopt;

    // TransactionSet не приймає операцій з невідомих рахунків, тож nullptr тут означає
    // помилку в самій програмі; правило в такому разі просто мовчить.
    const Account* sender = history.findAccount(transaction.from());
    if (sender == nullptr)
        return std::nullopt;

    const Cents limit = limitFor(sender->kind());
    if (transaction.amount() <= limit)
        return std::nullopt;

    // Рівно на ліміті — 0.5, удвічі більше за ліміт і вище — 1.
    const double score = static_cast<double>(transaction.amount()) / (2.0 * static_cast<double>(limit));
    return makeFinding(transaction, score,
        "сума " + formatMoney(transaction.amount()) + " перевищує ліміт " + formatMoney(limit) + " для рахунку "
            + formatAccountKind(sender->kind()));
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
