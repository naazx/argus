#pragma once

#include "argus/frequency_rule.h"

namespace argus {

// Те саме правило частоти, розв'язане «в лоб»: на кожній операції переглядає всю історію
// рахунку і рахує, скільки операцій потрапляють у вікно.
//
// Результат той самий, що в FrequencyRule (це перевіряє тест), а складність — O(k) на
// транзакцію, де k — кількість попередніх операцій рахунку, тобто O(n²) у гіршому разі.
// Існує для вимоги «два способи розв'язання і порівняння швидкодії» (заміри — етап 3).
class NaiveFrequencyRule final : public Rule {
public:
    // Кидає ValidationError, якщо maxCount або window не додатні.
    explicit NaiveFrequencyRule(FrequencyLimits limits);

    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) override;

private:
    FrequencyLimits limits_;
};

} // namespace argus
