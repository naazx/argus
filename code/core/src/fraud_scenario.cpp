#include "argus/fraud_scenario.h"

#include <utility>

#include "argus/errors.h"

namespace argus {

FraudScenario::FraudScenario(std::string name)
    : name_(std::move(name))
{
    if (name_.empty())
        throw ValidationError("scenario without a name");
}

void FraudScenario::addFraud(GeneratorContext& context, Timestamp time, const AccountId& from, const AccountId& to,
    Cents amount, TransactionType type) const
{
    context.addTransaction(DraftTransaction{time, from, to, amount, type, name_});
}

} // namespace argus
