#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace argus {

// Правильні відповіді: які транзакції насправді шахрайські і за яким сценарієм.
// Їх знає лише генератор даних (або людина, що розмітила файл labels.csv).
// Правила й Analyzer цього класу не бачать — інакше вони «підглядали» б у відповідь;
// ним користується тільки Evaluator, щоб оцінити, наскільки добре спрацювали правила.
class Labels {
public:
    // Кидає ValidationError, якщо id або сценарій порожні чи транзакція вже позначена.
    void add(std::string transactionId, std::string scenario);

    bool isFraud(const std::string& transactionId) const;
    // Назва сценарію; порожній рядок, якщо транзакція не шахрайська.
    const std::string& scenarioOf(const std::string& transactionId) const;

    std::size_t count() const noexcept { return scenarioById_.size(); }
    bool empty() const noexcept { return scenarioById_.empty(); }

    // Усі мітки: id транзакції → сценарій.
    const std::unordered_map<std::string, std::string>& all() const noexcept { return scenarioById_; }

private:
    std::unordered_map<std::string, std::string> scenarioById_;
};

} // namespace argus
