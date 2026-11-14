#pragma once

#include "argus/fraud_scenario.h"

namespace argus {

class AccountTakeoverScenario final : public FraudScenario {
public:
    AccountTakeoverScenario();
    void inject(GeneratorContext& context) const override;
};

} // namespace argus
