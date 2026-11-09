#include "argus/money_mule_scenario.h"

namespace argus {

MoneyMuleScenario::MoneyMuleScenario()
    : FraudScenario("money_mule")
{
}

void MoneyMuleScenario::inject(GeneratorContext& context) const
{
    const AccountId mule = context.addScenarioAccount("M", "Дроп", AccountKind::Personal);
    const AccountId source = context.pick(AccountKind::Business);

    Timestamp time = context.randomTime(context.start() + 3'600, context.end() - 3 * 3'600);
    const Cents total = context.randomCents(40'000'00, 90'000'00);
    addFraud(context, time, source, mule, total, TransactionType::Transfer);

    // Ділимо суму на рівні частини; остача від ділення лишається дропу.
    const int parts = context.randomInt(4, 6);
    const Cents part = total / parts;
    time += context.randomInt(600, 2'400);
    for (int i = 0; i < parts; ++i) {
        addFraud(context, time, mule, context.pick(AccountKind::Personal), part, TransactionType::Transfer);
        time += context.randomInt(10, 20);
    }
}

} // namespace argus
