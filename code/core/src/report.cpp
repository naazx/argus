#include "argus/report.h"

#include <utility>

#include "argus/errors.h"

namespace argus {

Report::Report(std::vector<std::string> ruleNames)
    : ruleNames_(std::move(ruleNames))
{
    for (const auto& name : ruleNames_)
        countByRule_.emplace(name, 0);
}

void Report::add(Finding finding)
{
    const auto counter = countByRule_.find(finding.ruleName);
    if (counter == countByRule_.end())
        throw ValidationError("the report has no rule '" + finding.ruleName + "'");

    ++counter->second;
    byTransaction_[finding.transactionId].push_back(findings_.size());
    findings_.push_back(std::move(finding));
}

std::size_t Report::countFor(const std::string& ruleName) const
{
    const auto it = countByRule_.find(ruleName);
    return it == countByRule_.end() ? 0 : it->second;
}

std::vector<const Finding*> Report::findingsFor(const std::string& transactionId) const
{
    std::vector<const Finding*> result;
    const auto it = byTransaction_.find(transactionId);
    if (it != byTransaction_.end()) {
        for (const std::size_t index : it->second)
            result.push_back(&findings_[index]);
    }
    return result;
}

bool Report::isSuspicious(const std::string& transactionId) const
{
    return byTransaction_.count(transactionId) != 0;
}

} // namespace argus
