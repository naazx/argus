#include "argus/card_testing_scenario.h"

namespace argus {

CardTestingScenario::CardTestingScenario()
    : FraudScenario("card_testing")
{
}

void CardTestingScenario::inject(GeneratorContext& context) const
{
    const AccountId victim = context.pick(AccountKind::Personal);
    const AccountId shop = context.pick(AccountKind::Merchant);

    // Друга половина періоду: у жертви вже є історія звичайних покупок.
    const Timestamp middle = context.start() + (context.end() - context.start()) / 2;
    Timestamp time = context.randomTime(middle, context.end() - 3'600);

    const int probes = context.randomInt(4, 6);
    for (int i = 0; i < probes; ++i) {
        addFraud(context, time, victim, shop, context.randomCents(1'00, 5'00), TransactionType::Payment);
        time += context.randomInt(8, 18);
    }

    time += context.randomInt(60, 180);
    addFraud(context, time, victim, shop, context.randomCents(5'000'00, 20'000'00), TransactionType::Payment);
}

} // namespace argus
