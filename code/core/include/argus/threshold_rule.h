#pragma once

#include "argus/rule.h"

namespace argus {

struct ThresholdLimits {
    Cents personal = 0;
    Cents business = 0;
    Cents merchant = 0;
};

class ThresholdRule final : public Rule {
public:
    explicit ThresholdRule(ThresholdLimits limits);

    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) override;

private:
    Cents limitFor(AccountKind kind) const;

    ThresholdLimits limits_;
};

} // namespace argus
