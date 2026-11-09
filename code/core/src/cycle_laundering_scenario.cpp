#include "argus/cycle_laundering_scenario.h"

#include <cmath>
#include <vector>

namespace argus {

CycleLaunderingScenario::CycleLaunderingScenario()
    : FraudScenario("cycle_laundering")
{
}

void CycleLaunderingScenario::inject(GeneratorContext& context) const
{
    const int size = context.randomInt(3, 5);
    std::vector<AccountId> ring;
    for (int i = 0; i < size; ++i)
        ring.push_back(context.addScenarioAccount("L", "Учасник каруселі", AccountKind::Personal));

    constexpr int kLaps = 2;
    Timestamp time = context.randomTime(context.start() + 3'600, context.end() - 12 * 3'600);
    Cents amount = context.randomCents(5'000'00, 9'500'00);
    for (int lap = 0; lap < kLaps; ++lap) {
        for (int i = 0; i < size; ++i) {
            const AccountId& from = ring[static_cast<std::size_t>(i)];
            const AccountId& to = ring[static_cast<std::size_t>((i + 1) % size)]; // останній передає першому
            addFraud(context, time, from, to, amount, TransactionType::Transfer);
            time += context.randomInt(300, 1'800);
            amount = static_cast<Cents>(std::llround(static_cast<double>(amount) * (1.0 - context.randomReal(0.01, 0.03))));
        }
    }
}

} // namespace argus
