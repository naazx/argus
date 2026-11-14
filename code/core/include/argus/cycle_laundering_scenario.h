#pragma once

#include "argus/fraud_scenario.h"

namespace argus {

class CycleLaunderingScenario final : public FraudScenario {
public:
    CycleLaunderingScenario();
    void inject(GeneratorContext& context) const override;
};

} // namespace argus
