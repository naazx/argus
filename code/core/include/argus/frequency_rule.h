#pragma once

#include <cstddef>
#include <deque>
#include <unordered_map>

#include "argus/rule.h"

namespace argus {

struct FrequencyLimits {
    std::size_t maxCount = 0;
    Timestamp window = 0;
};

class FrequencyRule final : public Rule {
public:
    explicit FrequencyRule(FrequencyLimits limits);

    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) override;
    void reset() override;

private:
    FrequencyLimits limits_;
    std::unordered_map<AccountId, std::deque<Timestamp>> windows_;
};

void validateFrequencyLimits(const FrequencyLimits& limits);
std::vector<std::string> frequencyArgs(std::size_t count, const FrequencyLimits& limits);
double frequencyScore(std::size_t count, const FrequencyLimits& limits);

} // namespace argus
