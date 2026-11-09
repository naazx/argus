#pragma once

#include "argus/analyzer.h"
#include "argus/cycle_rule.h"
#include "argus/deviation_rule.h"
#include "argus/frequency_rule.h"
#include "argus/threshold_rule.h"

namespace argus {

// Усі налаштування набору правил в одному місці: що ввімкнено і з якими параметрами.
// Значення за замовчуванням — стандартний набір застосунку. Вікно налаштувань змінює саме
// цю структуру, а на етапі 5 вона зберігатиметься в JSON.
struct RuleSettings {
    bool thresholdEnabled = true;
    ThresholdLimits threshold{10'000 * 100, 100'000 * 100, 100'000 * 100}; // у копійках

    bool frequencyEnabled = true;
    FrequencyLimits frequency{3, 60};

    bool deviationEnabled = true;
    DeviationLimits deviation{3.0, 3};

    bool cycleEnabled = true;
    CycleLimits cycle{5, 6 * 3'600};

    // Складене правило «Незвична велика сума» = відхилення І сума не менша за combinedMinAmount.
    // Окреме відхилення часто тривожить через звичайні перекази на кількасот гривень;
    // разом з умовою на суму хибних тривог майже немає.
    bool combinedEnabled = true;
    Cents combinedMinAmount = 2'000 * 100;
};

// Фабрика (патерн Factory): створює Analyzer з потрібними правилами за налаштуваннями.
// Хто користується аналізатором (вікно, тести), не знає конкретних класів правил і того,
// як їх збирати, — лише налаштування.
class RuleFactory {
public:
    // Кидає ValidationError, якщо якийсь параметр некоректний (перевіряють конструктори правил).
    Analyzer create(const RuleSettings& settings) const;
};

} // namespace argus
