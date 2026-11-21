#pragma once

#include <cstddef>
#include <unordered_map>

#include "argus/rule.h"

namespace argus {

struct DeviationLimits {
    double maxZScore = 0.0;
    std::size_t minHistory = 0;
    bool perType = true; // separate statistics for payments, transfers and withdrawals
};

class DeviationRule final : public Rule {
public:
    explicit DeviationRule(DeviationLimits limits);

    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) override;
    void reset() override;

private:
    class RunningStats {
    public:
        void add(double value);
        std::size_t count() const noexcept { return count_; }
        double mean() const noexcept { return mean_; }
        double standardDeviation() const;

    private:
        std::size_t count_ = 0;
        double mean_ = 0.0;
        double m2_ = 0.0;
    };

    DeviationLimits limits_;
    std::unordered_map<std::string, RunningStats> stats_; // key: account, or account and type
};

} // namespace argus
