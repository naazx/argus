#pragma once

#include <map>
#include <random>
#include <string>
#include <vector>

#include "argus/account.h"
#include "argus/labels.h"
#include "argus/transaction.h"
#include "argus/transaction_set.h"

namespace argus {

// Транзакція, яку генератор уже придумав, але ще не додав у набір: id з'явиться пізніше,
// коли всі операції будуть упорядковані за часом. scenario порожній для звичайної операції.
struct DraftTransaction {
    Timestamp time = 0;
    AccountId from;
    AccountId to;
    Cents amount = 0;
    TransactionType type = TransactionType::Payment;
    std::string scenario;
};

// Результат генерації: дані й правильні відповіді до них.
struct GeneratedData {
    TransactionSet data;
    Labels labels;
};

// «Робочий стіл» генератора: випадкові числа, створені рахунки й чернетки транзакцій.
// Його отримують і DataGenerator (звичайні операції), і сценарії шахрайства (FraudScenario),
// тому всі вони додають дані в одне місце й одним способом.
//
// Випадкові числа — std::mt19937 з заданим зерном: те саме зерно дає ті самі дані.
class GeneratorContext {
public:
    // Кидає ValidationError, якщо end не пізніше за start.
    GeneratorContext(unsigned seed, Timestamp start, Timestamp end);

    Timestamp start() const noexcept { return start_; }
    Timestamp end() const noexcept { return end_; }

    // Випадкові значення, межі включно.
    int randomInt(int min, int max);
    Cents randomCents(Cents min, Cents max);
    double randomReal(double min, double max);
    Timestamp randomTime(Timestamp from, Timestamp to);
    bool chance(int oneIn); // true з імовірністю 1 / oneIn

    // Створює рахунок з id «префікс + номер» (P001, P002…) і повертає id.
    // Звичайні рахунки можуть випадково вибиратися через pick(); рахунки, які створює
    // сценарій (дроп, рахунок шахрая), — ні, щоб у них не з'являлись звичайні операції.
    AccountId addAccount(const std::string& prefix, const std::string& owner, AccountKind kind);
    AccountId addScenarioAccount(const std::string& prefix, const std::string& owner, AccountKind kind);

    // Випадковий звичайний рахунок цього типу, не рівний except.
    // Кидає ValidationError, якщо такого рахунку немає.
    AccountId pick(AccountKind kind, const AccountId& except = "");
    const std::vector<AccountId>& accountsOf(AccountKind kind) const;

    void addTransaction(DraftTransaction draft);
    std::size_t transactionCount() const noexcept { return drafts_.size(); }

    // Упорядковує чернетки за часом, дає їм id (G000001, G000002…) і складає набір та мітки.
    // Кидає ValidationError, якщо генератор створив некоректну операцію (помилка в генераторі).
    GeneratedData build() const;

private:
    AccountId createAccount(const std::string& prefix, const std::string& owner, AccountKind kind);

    std::mt19937 random_;
    Timestamp start_;
    Timestamp end_;
    std::vector<Account> accounts_;
    std::map<AccountKind, std::vector<AccountId>> pickable_;
    std::map<std::string, int> nextNumber_; // для кожного префікса — наступний номер
    std::vector<DraftTransaction> drafts_;
};

} // namespace argus
