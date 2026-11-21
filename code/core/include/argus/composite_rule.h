#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "argus/rule.h"

namespace argus {

class CompositeRule : public Rule {
public:
    void add(std::unique_ptr<Rule> child, double weight = 1.0);
    std::size_t childCount() const noexcept { return children_.size(); }

    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) final;
    void reset() final;

protected:
    explicit CompositeRule(std::string name);

    struct ChildResult {
        double weight;
        std::optional<Finding> finding;
    };

    virtual std::optional<Finding> combine(const Transaction& transaction, const std::vector<ChildResult>& results) const = 0;

    static std::vector<Finding> firedParts(const std::vector<ChildResult>& results);

private:
    struct Child {
        std::unique_ptr<Rule> rule;
        double weight;
    };
    std::vector<Child> children_;
};

class AllOfRule final : public CompositeRule {
public:
    explicit AllOfRule(std::string name);

protected:
    std::optional<Finding> combine(const Transaction& transaction, const std::vector<ChildResult>& results) const override;
};

class AnyOfRule final : public CompositeRule {
public:
    explicit AnyOfRule(std::string name);

protected:
    std::optional<Finding> combine(const Transaction& transaction, const std::vector<ChildResult>& results) const override;
};

class WeightedRule final : public CompositeRule {
public:
    WeightedRule(std::string name, double threshold);

protected:
    std::optional<Finding> combine(const Transaction& transaction, const std::vector<ChildResult>& results) const override;

private:
    double threshold_;
};

} // namespace argus
