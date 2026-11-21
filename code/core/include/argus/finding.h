#pragma once

#include <string>
#include <vector>

namespace argus {

enum class ReasonCode { Custom, Threshold, Frequency, Deviation, Cycle, AllOf, AnyOf, Weighted };

struct Finding {
    std::string transactionId;
    std::string ruleName;
    double score = 0.0;
    std::string reason; // English sentence, built from code, args and parts
    ReasonCode code = ReasonCode::Custom;
    std::vector<std::string> args; // values for the reason template: %1, %2, …
    std::vector<Finding> parts;    // what the child rules found (composite rules only)
};

// English template of a reason with %1, %2, … placeholders; empty for Custom and composite codes.
std::string reasonTemplate(ReasonCode code);

std::string describe(ReasonCode code, const std::vector<std::string>& args, const std::vector<Finding>& parts);

} // namespace argus
