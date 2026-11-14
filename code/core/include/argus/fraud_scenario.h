#pragma once

#include <string>

#include "argus/generator_context.h"

namespace argus {

class FraudScenario {
public:
    explicit FraudScenario(std::string name);
    virtual ~FraudScenario() = default;

    FraudScenario(const FraudScenario&) = delete;
    FraudScenario& operator=(const FraudScenario&) = delete;

    const std::string& name() const noexcept { return name_; }

    virtual void inject(GeneratorContext& context) const = 0;

protected:
    void addFraud(GeneratorContext& context, Timestamp time, const AccountId& from, const AccountId& to, Cents amount,
        TransactionType type) const;

private:
    std::string name_;
};

} // namespace argus
