#include "argus/rule_factory.h"

#include <memory>

#include "argus/composite_rule.h"

namespace argus {

Analyzer RuleFactory::create(const RuleSettings& settings) const
{
    Analyzer analyzer;
    if (settings.thresholdEnabled)
        analyzer.addRule(std::make_unique<ThresholdRule>(settings.threshold));
    if (settings.frequencyEnabled)
        analyzer.addRule(std::make_unique<FrequencyRule>(settings.frequency));
    if (settings.deviationEnabled)
        analyzer.addRule(std::make_unique<DeviationRule>(settings.deviation));
    if (settings.cycleEnabled)
        analyzer.addRule(std::make_unique<CycleRule>(settings.cycle));

    if (settings.combinedEnabled) {
        // Вкладені правила — окремі об'єкти, не ті, що вище: у кожного правила своя пам'ять
        // (статистика, вікна), і ділити її між двома власниками не можна.
        auto combined = std::make_unique<AllOfRule>("Незвична велика сума");
        combined->add(std::make_unique<DeviationRule>(settings.deviation));
        const Cents minAmount = settings.combinedMinAmount;
        combined->add(std::make_unique<ThresholdRule>(ThresholdLimits{minAmount, minAmount, minAmount}));
        analyzer.addRule(std::move(combined));
    }
    return analyzer;
}

} // namespace argus
