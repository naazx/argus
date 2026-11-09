#pragma once

#include "argus/fraud_scenario.h"

namespace argus {

// Рахунок-дроп (money mule): на новий рахунок приходить 40–90 тис. грн від компанії, а за
// 10–40 хвилин дроп швидко, з інтервалом 10–20 с, розкидає гроші на 4–6 інших рахунків.
// Має ловити: FrequencyRule (серія переказів) і ThresholdRule (частини понад ліміт).
// Вхідний переказ від компанії не ловить ніхто: для бізнесу така сума звичайна.
class MoneyMuleScenario final : public FraudScenario {
public:
    MoneyMuleScenario();
    void inject(GeneratorContext& context) const override;
};

} // namespace argus
