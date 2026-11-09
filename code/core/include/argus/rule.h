#pragma once

#include <optional>
#include <string>

#include "argus/finding.h"
#include "argus/transaction_history.h"

namespace argus {

// Абстрактний базовий клас усіх правил виявлення аномалій (патерн Strategy):
// Analyzer працює лише з Rule і не знає, які саме правила в нього є. Нове правило —
// новий нащадок, код Analyzer при цьому не змінюється (принцип відкритості/закритості).
//
// Правило отримує транзакції по одній у порядку часу. history містить лише операції
// ДО поточної: як у реальній системі, майбутнього на момент операції ще немає.
class Rule {
public:
    // Кидає ValidationError, якщо назва порожня.
    explicit Rule(std::string name);
    virtual ~Rule() = default;

    // Правила живуть у Analyzer через unique_ptr і не копіюються. Заборона копіювання
    // в базовому класі захищає від «зрізання» (slicing): копія Rule з нащадка втратила б
    // усе, що додав нащадок.
    Rule(const Rule&) = delete;
    Rule& operator=(const Rule&) = delete;

    // Назва для звіту й інтерфейсу. У межах одного Analyzer назви унікальні.
    const std::string& name() const noexcept { return name_; }

    // Перевіряє одну транзакцію. Повертає Finding, якщо транзакція підозріла, інакше nullopt.
    // Чисто віртуальний метод: кожне правило реалізує свою перевірку.
    virtual std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) = 0;

    // Забуває все, що правило накопичило (вікна, статистику), перед новим аналізом.
    // Правилам без стану перевизначати не треба.
    virtual void reset() {}

protected:
    // Для нащадків: Finding з id транзакції і назвою цього правила; score обрізається до [0, 1].
    Finding makeFinding(const Transaction& transaction, double score, std::string reason) const;

private:
    std::string name_;
};

} // namespace argus
