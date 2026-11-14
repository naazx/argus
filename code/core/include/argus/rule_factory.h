#pragma once

#include "argus/analyzer.h"
#include "argus/cycle_rule.h"
#include "argus/deviation_rule.h"
#include "argus/frequency_rule.h"
#include "argus/threshold_rule.h"

namespace argus {

struct RuleSettings {
    bool thresholdEnabled = true;
    ThresholdLimits threshold{10'000 * 100, 100'000 * 100, 100'000 * 100};

    bool frequencyEnabled = true;
    FrequencyLimits frequency{3, 60};

    bool deviationEnabled = true;
    DeviationLimits deviation{3.0, 3};

    bool cycleEnabled = true;
    CycleLimits cycle{5, 6 * 3'600};

    bool combinedEnabled = true;
    Cents combinedMinAmount = 2'000 * 100;
};

class RuleFactory {
public:
    Analyzer create(const RuleSettings& settings) const;
};

} // namespace argus
