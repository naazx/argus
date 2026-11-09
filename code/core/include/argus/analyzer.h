#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "argus/report.h"
#include "argus/rule.h"
#include "argus/transaction_set.h"

namespace argus {

// Проганяє транзакції через набір правил і збирає результат у Report.
//
// Знає лише абстрактний Rule (інверсія залежностей): нові правила додаються через addRule,
// а код Analyzer не змінюється. Володіє правилами через unique_ptr — це композиція:
// правила живуть, поки живе аналізатор.
class Analyzer {
public:
    // Кидає ValidationError, якщо rule порожній або правило з такою назвою вже є.
    void addRule(std::unique_ptr<Rule> rule);
    std::size_t ruleCount() const noexcept { return rules_.size(); }

    // Аналізує всі транзакції набору в порядку часу. Кожне правило бачить лише операції,
    // що були до поточної. Перед аналізом стан правил скидається, тому run можна викликати
    // повторно на інших даних.
    Report run(const TransactionSet& data);

private:
    std::vector<std::unique_ptr<Rule>> rules_;
};

} // namespace argus
