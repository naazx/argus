#pragma once

#include "argus/frequency_rule.h"

namespace argus {

class NaiveFrequencyRule final : public Rule {
public:
    explicit NaiveFrequencyRule(FrequencyLimits limits);

    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) override;

private:
    FrequencyLimits limits_;
};

} // namespace argus
