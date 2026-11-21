#pragma once

#include <memory>
#include <string>
#include <utility>

#include "argus/analyzer.h"

class RuleTestData {
public:
    RuleTestData()
    {
        set_.addAccount(argus::Account("ACC1", "Olena", argus::AccountKind::Personal));
        set_.addAccount(argus::Account("BIZ1", "Sunflower Ltd", argus::AccountKind::Business));
        set_.addAccount(argus::Account("SHOP", "Coffee shop", argus::AccountKind::Merchant));
    }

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

    RuleTestData& transfer(argus::Timestamp time, argus::Cents hryvnias, const argus::AccountId& from = "ACC1",
        const argus::AccountId& to = "BIZ1")
    {
        set_.add(argus::Transaction("T" + std::to_string(next_++), time, from, to, hryvnias * 100,
            argus::TransactionType::Transfer));
        return *this;
    }

    const argus::TransactionSet& set() const { return set_; }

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
