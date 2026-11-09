#pragma once

#include <memory>
#include <string>
#include <utility>

#include "argus/analyzer.h"

// Спільна підготовка для тестів правил: набір з трьома рахунками і швидке додавання операцій.
class RuleTestData {
public:
    RuleTestData()
    {
        set_.addAccount(argus::Account("ACC1", "Олена", argus::AccountKind::Personal));
        set_.addAccount(argus::Account("BIZ1", "ТОВ «Сонях»", argus::AccountKind::Business));
        set_.addAccount(argus::Account("SHOP", "Кав'ярня", argus::AccountKind::Merchant));
    }

    // Оплата з рахунку from у SHOP. Суми в гривнях, для зручності читання тестів.
    RuleTestData& pay(argus::Timestamp time, argus::Cents hryvnias, const argus::AccountId& from = "ACC1")
    {
        set_.add(argus::Transaction("T" + std::to_string(next_++), time, from, "SHOP", hryvnias * 100,
            argus::TransactionType::Payment));
        return *this;
    }

    RuleTestData& deposit(argus::Timestamp time, argus::Cents hryvnias, const argus::AccountId& to = "ACC1")
    {
        set_.add(argus::Transaction("T" + std::to_string(next_++), time, "", to, hryvnias * 100,
            argus::TransactionType::Deposit));
        return *this;
    }

    const argus::TransactionSet& set() const { return set_; }

    // Прогнати одне правило через Analyzer, як це робить застосунок.
    argus::Report run(std::unique_ptr<argus::Rule> rule) const
    {
        argus::Analyzer analyzer;
        analyzer.addRule(std::move(rule));
        return analyzer.run(set_);
    }

private:
    argus::TransactionSet set_;
    int next_ = 1;
};
