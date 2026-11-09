#pragma once

#include "argus/fraud_scenario.h"

namespace argus {

// Захоплення рахунку: людина, яка зазвичай платить дрібно, раптом переказує 15–50 тис. грн
// на новий, нікому не відомий рахунок; іноді через 5–10 хвилин ще раз.
// Має ловити: ThresholdRule і DeviationRule.
class AccountTakeoverScenario final : public FraudScenario {
public:
    AccountTakeoverScenario();
    void inject(GeneratorContext& context) const override;
};

} // namespace argus
