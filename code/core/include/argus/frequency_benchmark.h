#pragma once

#include <cstddef>
#include <functional>
#include <vector>

#include "argus/frequency_rule.h"
#include "argus/transaction_set.h"

namespace argus {

struct BenchmarkPoint {
    std::size_t transactions = 0;
    double slidingWindowMs = 0.0;
    double naiveMs = 0.0;
    bool sameResult = false;
};

class FrequencyBenchmark {
public:
    FrequencyBenchmark(FrequencyLimits limits, std::size_t accounts, unsigned seed);

    BenchmarkPoint measure(std::size_t transactions) const;
    std::vector<BenchmarkPoint> measure(const std::vector<std::size_t>& sizes) const;
    // Calls onPoint after every size; returning false stops early. Returns the points measured so far.
    std::vector<BenchmarkPoint> measure(const std::vector<std::size_t>& sizes,
        const std::function<bool(const BenchmarkPoint&)>& onPoint) const;

    TransactionSet makeData(std::size_t transactions) const;

private:
    FrequencyLimits limits_;
    std::size_t accounts_;
    unsigned seed_;
};

} // namespace argus
