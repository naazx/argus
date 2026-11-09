#include "argus/default_rules.h"

#include <memory>

#include "argus/deviation_rule.h"
#include "argus/frequency_rule.h"
#include "argus/threshold_rule.h"

namespace argus {

Analyzer makeDefaultAnalyzer()
{
    Analyzer analyzer;
    // Суми в копійках: 10'000 * 100 — це 10 000 грн. Поля структур ідуть у порядку оголошення.
    analyzer.addRule(std::make_unique<ThresholdRule>(ThresholdLimits{10'000 * 100, 100'000 * 100, 100'000 * 100}));
    analyzer.addRule(std::make_unique<FrequencyRule>(FrequencyLimits{3, 60}));
    analyzer.addRule(std::make_unique<DeviationRule>(DeviationLimits{3.0, 3}));
    return analyzer;
}

} // namespace argus
