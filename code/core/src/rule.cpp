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
    Finding finding{transaction.id(), name_, std::clamp(score, 0.0, 1.0), std::move(reason)};
    finding.args = {finding.reason};
    return finding;
}

Finding Rule::makeFinding(const Transaction& transaction, double score, ReasonCode code, std::vector<std::string> args,
    std::vector<Finding> parts) const
{
    Finding finding{transaction.id(), name_, std::clamp(score, 0.0, 1.0), describe(code, args, parts)};
    finding.code = code;
    finding.args = std::move(args);
    finding.parts = std::move(parts);
    return finding;
}

} // namespace argus
