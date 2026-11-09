#pragma once

#include <string>

#include "argus/generator_context.h"

namespace argus {

// Абстрактний сценарій шахрайства для генератора даних — ще одне місце поліморфізму:
// DataGenerator не знає, які сценарії вбудовує, він лише викликає inject.
// Кожен сценарій додає свої транзакції з міткою name(), тому відповідь відома наперед.
class FraudScenario {
public:
    // Кидає ValidationError, якщо назва порожня. Назва йде в labels.csv, тому латиницею.
    explicit FraudScenario(std::string name);
    virtual ~FraudScenario() = default;

    FraudScenario(const FraudScenario&) = delete;
    FraudScenario& operator=(const FraudScenario&) = delete;

    const std::string& name() const noexcept { return name_; }

    // Додає в context одну «серію» цього шахрайства: свої рахунки (якщо треба) і транзакції.
    virtual void inject(GeneratorContext& context) const = 0;

protected:
    // Для нащадків: додати транзакцію з міткою цього сценарію.
    void addFraud(GeneratorContext& context, Timestamp time, const AccountId& from, const AccountId& to, Cents amount,
        TransactionType type) const;

private:
    std::string name_;
};

} // namespace argus
