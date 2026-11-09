#pragma once

#include <cstddef>
#include <unordered_map>

#include "argus/rule.h"

namespace argus {

// Параметри правила відхилення.
struct DeviationLimits {
    double maxZScore = 0.0;     // скільки стандартних відхилень вище середнього ще нормально
    std::size_t minHistory = 0; // скільки операцій рахунку потрібно, щоб судити про «звичне»
};

// Правило відхилення: сума набагато більша за звичну для цього рахунку.
//
// Міра — z-оцінка: z = (сума − середнє) / стандартне відхилення попередніх сум рахунку.
// Середнє і дисперсія оновлюються онлайн алгоритмом Велфорда: для кожного рахунку
// зберігаються лише три числа, а не вся історія. O(1) на транзакцію.
// Перевіряються лише суми, вищі за середню: дрібна покупка шахрайством не є.
class DeviationRule final : public Rule {
public:
    // Кидає ValidationError, якщо maxZScore не додатний або minHistory < 2
    // (з однієї операції стандартне відхилення не порахувати).
    explicit DeviationRule(DeviationLimits limits);

    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) override;
    void reset() override;

private:
    // Накопичена статистика сум одного рахунку (алгоритм Велфорда).
    class RunningStats {
    public:
        void add(double value);
        std::size_t count() const noexcept { return count_; }
        double mean() const noexcept { return mean_; }
        double standardDeviation() const; // генеральне: корінь з m2 / count

    private:
        std::size_t count_ = 0;
        double mean_ = 0.0;
        double m2_ = 0.0; // сума квадратів відхилень від поточного середнього
    };

    DeviationLimits limits_;
    std::unordered_map<AccountId, RunningStats> stats_;
};

} // namespace argus
