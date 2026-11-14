#pragma once

#include "argus/fraud_scenario.h"

namespace argus {

class CardTestingScenario final : public FraudScenario {
public:
    CardTestingScenario();
    void inject(GeneratorContext& context) const override;
};

} // namespace argus
