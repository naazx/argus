#pragma once

#include "argus/fraud_scenario.h"

namespace argus {

// Перевірка вкраденої картки: шахрай робить 4–6 покупок по 1–5 грн з інтервалом 8–18 с,
// щоб переконатися, що картка працює, а через 1–3 хвилини — одну велику покупку в тому ж магазині.
// Має ловити: FrequencyRule (дрібні покупки), DeviationRule і часто ThresholdRule (велика).
// Перші три дрібні покупки не ловить ніхто — вони ще не відрізняються від норми.
class CardTestingScenario final : public FraudScenario {
public:
    CardTestingScenario();
    void inject(GeneratorContext& context) const override;
};

} // namespace argus
