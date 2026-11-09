#pragma once

#include "argus/fraud_scenario.h"

namespace argus {

// «Карусель» для відмивання грошей: 3–5 нових рахунків двічі передають гроші по колу
// L1 → L2 → … → L1 з інтервалом 5–30 хв, щоразу трохи менше (комісія 1–3 %).
// Суми 5–9.5 тис. грн — навмисно під лімітом правила порогу, а інтервали задовгі для правила
// частоти. Ловить лише CycleRule: перший раз — на переказі, що замикає коло, а на другому колі —
// на кожному переказі.
class CycleLaunderingScenario final : public FraudScenario {
public:
    CycleLaunderingScenario();
    void inject(GeneratorContext& context) const override;
};

} // namespace argus
