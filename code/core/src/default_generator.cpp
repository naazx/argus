#include "argus/default_generator.h"

#include <memory>

#include "argus/account_takeover_scenario.h"
#include "argus/card_testing_scenario.h"
#include "argus/cycle_laundering_scenario.h"
#include "argus/money_mule_scenario.h"

namespace argus {

DataGenerator makeDefaultGenerator(unsigned seed)
{
    GeneratorSettings settings;
    settings.seed = seed;

    DataGenerator generator(settings);
    generator.addScenario(std::make_unique<CardTestingScenario>(), 4);
    generator.addScenario(std::make_unique<AccountTakeoverScenario>(), 4);
    generator.addScenario(std::make_unique<MoneyMuleScenario>(), 3);
    generator.addScenario(std::make_unique<CycleLaunderingScenario>(), 3);
    return generator;
}

} // namespace argus
