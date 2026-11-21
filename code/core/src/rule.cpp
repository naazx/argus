#include "argus/rule.h"

#include <algorithm>
#include <utility>

#include "argus/errors.h"

namespace argus {

Rule::Rule(std::string name)
    : name_(std::move(name))
{
    if (name_.empty())
        throw ValidationError("rule without a name");
}

Finding Rule::makeFinding(const Transaction& transaction, double score, std::string reason) const
{
    return Finding{transaction.id(), name_, std::clamp(score, 0.0, 1.0), std::move(reason)};
}

} // namespace argus
