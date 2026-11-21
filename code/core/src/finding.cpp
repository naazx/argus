#include "argus/finding.h"

namespace argus {

std::string reasonTemplate(ReasonCode code)
{
    switch (code) {
    case ReasonCode::Threshold: return "amount %1 exceeds the limit %2 for a %3 account";
    case ReasonCode::Frequency: return "%1 transactions in %2 s, allowed at most %3";
    case ReasonCode::Deviation: return "amount %1 is %2 standard deviations above the usual %3 for a %4 (allowed up to %5)";
    case ReasonCode::Cycle: return "money went around the cycle %1 in %2 min";
    case ReasonCode::Weighted: return "weighted score %1 (threshold %2): %3";
    case ReasonCode::Custom:
    case ReasonCode::AllOf:
    case ReasonCode::AnyOf: break;
    }
    return {};
}

namespace {

std::string fill(std::string text, const std::vector<std::string>& args)
{
    // replace from the highest number so that %1 never eats the start of %10
    for (std::size_t i = args.size(); i > 0; --i) {
        const std::string marker = "%" + std::to_string(i);
        for (std::size_t pos = text.find(marker); pos != std::string::npos; pos = text.find(marker, pos + args[i - 1].size()))
            text.replace(pos, marker.size(), args[i - 1]);
    }
    return text;
}

std::string joinParts(const std::vector<Finding>& parts)
{
    std::string text;
    for (const Finding& part : parts) {
        if (!text.empty())
            text += "; ";
        text += part.ruleName + ": " + part.reason;
    }
    return text;
}

} // namespace

std::string describe(ReasonCode code, const std::vector<std::string>& args, const std::vector<Finding>& parts)
{
    switch (code) {
    case ReasonCode::AllOf:
    case ReasonCode::AnyOf: return joinParts(parts);
    case ReasonCode::Weighted: {
        std::vector<std::string> withParts = args;
        withParts.push_back(joinParts(parts));
        return fill(reasonTemplate(code), withParts);
    }
    case ReasonCode::Custom: return args.empty() ? std::string() : args.front();
    default: return fill(reasonTemplate(code), args);
    }
}

} // namespace argus
