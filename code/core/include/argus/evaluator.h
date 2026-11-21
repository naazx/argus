#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "argus/labels.h"
#include "argus/report.h"

namespace argus {

struct RuleQuality {
    std::string ruleName;
    std::size_t truePositives = 0;
    std::size_t falsePositives = 0;
    std::size_t falseNegatives = 0;

    double precision() const;
    double recall() const;
    double f1() const;
};

struct ScenarioCoverage {
    std::string scenario;
    std::size_t total = 0;
    std::size_t caught = 0;
};

class Evaluator {
public:
    static inline const std::string kAllRules = "All rules combined";

    std::vector<RuleQuality> evaluate(const Report& report, const Labels& labels) const;

    std::vector<ScenarioCoverage> coverage(const Report& report, const Labels& labels) const;
};

} // namespace argus
