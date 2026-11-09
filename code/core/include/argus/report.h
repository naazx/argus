#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "argus/finding.h"

namespace argus {

// Результат аналізу: усі спрацювання і статистика, скільки разів спрацювало кожне правило
// (додаткове завдання варіанту). Сам нічого не аналізує, лише зберігає й відповідає на питання.
class Report {
public:
    // Назви правил задаються наперед, щоб у статистиці були й ті, що не спрацювали жодного разу.
    explicit Report(std::vector<std::string> ruleNames = {});

    // Кидає ValidationError, якщо правила з такою назвою немає в звіті.
    void add(Finding finding);
    void countAnalyzedTransaction() noexcept { ++analyzedCount_; }

    const std::vector<Finding>& findings() const noexcept { return findings_; }
    const std::vector<std::string>& ruleNames() const noexcept { return ruleNames_; }
    std::size_t analyzedCount() const noexcept { return analyzedCount_; }

    // Скільки разів спрацювало правило; 0 для невідомої назви.
    std::size_t countFor(const std::string& ruleName) const;

    // Спрацювання на одній транзакції, у порядку правил. O(1) пошук + розмір результату.
    std::vector<const Finding*> findingsFor(const std::string& transactionId) const;
    bool isSuspicious(const std::string& transactionId) const;
    // Скільки різних транзакцій має хоча б одне спрацювання.
    std::size_t suspiciousCount() const noexcept { return byTransaction_.size(); }

private:
    std::vector<std::string> ruleNames_;
    std::vector<Finding> findings_;
    std::unordered_map<std::string, std::size_t> countByRule_;
    // Індекс: id транзакції → номери її спрацювань у findings_. Номери, а не вказівники:
    // vector при рості переносить елементи, і вказівники зіпсувались би, а номери — ні.
    std::unordered_map<std::string, std::vector<std::size_t>> byTransaction_;
    std::size_t analyzedCount_ = 0;
};

} // namespace argus
