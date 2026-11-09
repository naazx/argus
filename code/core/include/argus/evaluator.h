#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "argus/labels.h"
#include "argus/report.h"

namespace argus {

// Якість одного правила в порівнянні з правильними відповідями.
struct RuleQuality {
    std::string ruleName;
    std::size_t truePositives = 0;  // спрацювало на шахрайстві — влучило
    std::size_t falsePositives = 0; // спрацювало на чесній операції — хибна тривога
    std::size_t falseNegatives = 0; // шахрайство, яке правило пропустило

    // Точність: яка частка спрацювань — справжнє шахрайство. TP / (TP + FP).
    double precision() const;
    // Повнота: яку частку всього шахрайства правило знайшло. TP / (TP + FN).
    double recall() const;
    // F1 — одне число, що поєднує обидві: середнє гармонійне точності й повноти.
    double f1() const;
};

// Скільки транзакцій одного сценарію знайшло хоча б одне правило.
struct ScenarioCoverage {
    std::string scenario;
    std::size_t total = 0;
    std::size_t caught = 0;
};

// Порівнює Report з Labels і рахує якість правил. Сам нічого не аналізує й не змінює:
// бере готові результати й готові відповіді.
class Evaluator {
public:
    // Назва рядка, де всі правила вважаються одним: транзакція підозріла, якщо спрацювало будь-яке.
    static inline const std::string kAllRules = "Усі правила разом";

    // Якість кожного правила зі звіту в його порядку, а останнім рядком — kAllRules.
    std::vector<RuleQuality> evaluate(const Report& report, const Labels& labels) const;

    // Для кожного сценарію з міток (за алфавітом): скільки його транзакцій позначено підозрілими.
    std::vector<ScenarioCoverage> coverage(const Report& report, const Labels& labels) const;
};

} // namespace argus
