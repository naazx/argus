#pragma once

#include <string>

namespace argus {

struct Finding {
    std::string transactionId;
    std::string ruleName;
    double score = 0.0;
    std::string reason;
};

} // namespace argus
