#include "argus/account_takeover_scenario.h"

namespace argus {

AccountTakeoverScenario::AccountTakeoverScenario()
    : FraudScenario("account_takeover")
{
}

void AccountTakeoverScenario::inject(GeneratorContext& context) const
{
    const AccountId victim = context.pick(AccountKind::Personal);
    // Рахунок шахрая створює сам сценарій, і звичайних операцій у нього не буде.
    const AccountId thief = context.addScenarioAccount("X", "Невідомий одержувач", AccountKind::Personal);

    const Timestamp middle = context.start() + (context.end() - context.start()) / 2;
    Timestamp time = context.randomTime(middle, context.end() - 3'600);

    const int transfers = context.randomInt(1, 2);
    for (int i = 0; i < transfers; ++i) {
        addFraud(context, time, victim, thief, context.randomCents(15'000'00, 50'000'00), TransactionType::Transfer);
        time += context.randomInt(300, 600);
    }
}

} // namespace argus
