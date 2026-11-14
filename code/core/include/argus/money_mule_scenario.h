#pragma once

#include "argus/fraud_scenario.h"

namespace argus {

class MoneyMuleScenario final : public FraudScenario {
public:
    MoneyMuleScenario();
    void inject(GeneratorContext& context) const override;
};

} // namespace argus
