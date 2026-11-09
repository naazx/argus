#pragma once

#include "argus/rule.h"

namespace argus {

// Ліміти суми однієї операції для кожного типу рахунку: для бізнесу норма інша, ніж для людини.
struct ThresholdLimits {
    Cents personal = 0;
    Cents business = 0;
    Cents merchant = 0;
};

// Правило порогу: сума, яку рахунок витрачає чи переказує за раз, більша за ліміт
// для його типу. Поповнення (deposit) не перевіряються: у них немає відправника.
// O(1) на транзакцію.
class ThresholdRule final : public Rule {
public:
    // Кидає ValidationError, якщо якийсь ліміт не додатний.
    explicit ThresholdRule(ThresholdLimits limits);

    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) override;

private:
    Cents limitFor(AccountKind kind) const;

    ThresholdLimits limits_;
};

} // namespace argus
