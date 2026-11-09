#include "argus/labels.h"

#include <utility>

#include "argus/errors.h"

namespace argus {

void Labels::add(std::string transactionId, std::string scenario)
{
    if (transactionId.empty())
        throw ValidationError("мітка без ідентифікатора транзакції");
    if (scenario.empty())
        throw ValidationError("транзакція " + transactionId + ": не вказано сценарій");

    const std::string id = transactionId; // для повідомлення: transactionId нижче переміщується
    if (!scenarioById_.emplace(std::move(transactionId), std::move(scenario)).second)
        throw ValidationError("транзакція " + id + " уже позначена");
}

bool Labels::isFraud(const std::string& transactionId) const
{
    return scenarioById_.count(transactionId) != 0;
}

const std::string& Labels::scenarioOf(const std::string& transactionId) const
{
    static const std::string kNone;
    const auto it = scenarioById_.find(transactionId);
    return it == scenarioById_.end() ? kNone : it->second;
}

} // namespace argus
