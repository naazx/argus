#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "argus/rule.h"

namespace argus {

// Складене правило (патерн Composite): саме є правилом і складається з інших правил,
// простих або теж складених. Analyzer не відрізняє його від простого — це і є суть патерну.
//
// Абстрактний клас. Спільний алгоритм у inspect (патерн Template Method): спитати всіх
// дітей, а потім викликати combine — крок, який кожен нащадок робить по-своєму (І / АБО / вага).
class CompositeRule : public Rule {
public:
    // Додає дочірнє правило, складене правило стає його власником. Вага потрібна лише
    // WeightedRule, решта її ігнорує. Кидає ValidationError для nullptr або ваги ≤ 0.
    void add(std::unique_ptr<Rule> child, double weight = 1.0);
    std::size_t childCount() const noexcept { return children_.size(); }

    // final: нащадки не перевизначають сам алгоритм, лише крок combine.
    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) final;
    void reset() final;

protected:
    explicit CompositeRule(std::string name);

    // Результат однієї дитини для combine.
    struct ChildResult {
        double weight;
        std::optional<Finding> finding;
    };

    // Вирішує, чи спрацювало складене правило, за відповідями всіх дітей (їх щонайменше одна).
    virtual std::optional<Finding> combine(const Transaction& transaction, const std::vector<ChildResult>& results) const = 0;

    // Причини дітей, що спрацювали, через «; ».
    static std::string joinReasons(const std::vector<ChildResult>& results);

private:
    struct Child {
        std::unique_ptr<Rule> rule;
        double weight;
    };
    std::vector<Child> children_;
};

// І: спрацьовує, коли спрацювали всі вкладені правила. Підозра — найменша з їхніх.
// Підвищує точність: хибна тривога одного правила не пройде, якщо інше з ним не згодне.
class AllOfRule final : public CompositeRule {
public:
    explicit AllOfRule(std::string name);

protected:
    std::optional<Finding> combine(const Transaction& transaction, const std::vector<ChildResult>& results) const override;
};

// АБО: спрацьовує, коли спрацювало хоча б одне. Підозра — найбільша. Підвищує повноту.
class AnyOfRule final : public CompositeRule {
public:
    explicit AnyOfRule(std::string name);

protected:
    std::optional<Finding> combine(const Transaction& transaction, const std::vector<ChildResult>& results) const override;
};

// Зважене голосування: Σ(вага × підозра спрацьованих) / Σ(усіх ваг) ≥ поріг.
// Компроміс між І та АБО: одне сильне правило або кілька слабших разом.
class WeightedRule final : public CompositeRule {
public:
    // Кидає ValidationError, якщо поріг не в (0, 1].
    WeightedRule(std::string name, double threshold);

protected:
    std::optional<Finding> combine(const Transaction& transaction, const std::vector<ChildResult>& results) const override;

private:
    double threshold_;
};

} // namespace argus
