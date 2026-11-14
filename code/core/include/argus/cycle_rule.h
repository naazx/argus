#pragma once

#include <cstddef>
#include <vector>

#include "argus/rule.h"

namespace argus {

struct CycleLimits {
    std::size_t maxLength = 0;
    Timestamp window = 0;
};

class CycleRule final : public Rule {
public:
    explicit CycleRule(CycleLimits limits);

    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) override;

private:
    bool search(const TransactionHistory& history, std::vector<AccountId>& path, const AccountId& target,
        Timestamp notBefore, Timestamp& firstTime) const;

    CycleLimits limits_;
};

} // namespace argus
