#pragma once

#include <cstddef>
#include <deque>
#include <unordered_map>

#include "argus/rule.h"

namespace argus {

// Параметри частотного правила: не більше maxCount операцій з рахунку за window секунд.
// Операція потрапляє у вікно, якщо від неї до поточної минуло менше за window.
struct FrequencyLimits {
    std::size_t maxCount = 0;
    Timestamp window = 0;
};

// Правило частоти: забагато операцій з одного рахунку за короткий час
// (так виглядає перевірка вкраденої картки дрібними покупками).
//
// Алгоритм — ковзне вікно. Для кожного рахунку зберігається черга часів його операцій,
// що потрапляють у вікно. Нова операція додається в кінець, а застарілі вибуваються з
// початку. Кожен час потрапляє в чергу і вибуває з неї один раз, тому сумарно O(n) на
// весь аналіз, O(1) амортизовано на транзакцію. Порівняй з NaiveFrequencyRule.
class FrequencyRule final : public Rule {
public:
    // Кидає ValidationError, якщо maxCount або window не додатні.
    explicit FrequencyRule(FrequencyLimits limits);

    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) override;
    void reset() override;

private:
    FrequencyLimits limits_;
    // Для кожного рахунку — часи його операцій у межах вікна, від старих до нових.
    std::unordered_map<AccountId, std::deque<Timestamp>> windows_;
};

// Спільне для обох частотних правил: перевірити параметри й сформувати Finding.
// Вільні функції, а не базовий клас: правила не є «різновидом» одне одного, це два
// способи розв'язати ту саму задачу.
void validateFrequencyLimits(const FrequencyLimits& limits);
std::string describeFrequency(std::size_t count, const FrequencyLimits& limits);
double frequencyScore(std::size_t count, const FrequencyLimits& limits);

} // namespace argus
