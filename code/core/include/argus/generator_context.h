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

struct DraftTransaction {
    Timestamp time = 0;
    AccountId from;
    AccountId to;
    Cents amount = 0;
    TransactionType type = TransactionType::Payment;
    std::string scenario;
};

struct GeneratedData {
    TransactionSet data;
    Labels labels;
};

class GeneratorContext {
public:
    GeneratorContext(unsigned seed, Timestamp start, Timestamp end);

    Timestamp start() const noexcept { return start_; }
    Timestamp end() const noexcept { return end_; }

    int randomInt(int min, int max);
    Cents randomCents(Cents min, Cents max);
    double randomReal(double min, double max);
    Timestamp randomTime(Timestamp from, Timestamp to);
    bool chance(int oneIn);

    AccountId addAccount(const std::string& prefix, const std::string& owner, AccountKind kind);
    AccountId addScenarioAccount(const std::string& prefix, const std::string& owner, AccountKind kind);

    AccountId pick(AccountKind kind, const AccountId& except = "");
    const std::vector<AccountId>& accountsOf(AccountKind kind) const;

    void addTransaction(DraftTransaction draft);
    std::size_t transactionCount() const noexcept { return drafts_.size(); }

    GeneratedData build() const;

private:
    AccountId createAccount(const std::string& prefix, const std::string& owner, AccountKind kind);

    std::mt19937 random_;
    Timestamp start_;
    Timestamp end_;
    std::vector<Account> accounts_;
    std::map<AccountKind, std::vector<AccountId>> pickable_;
    std::map<std::string, int> nextNumber_;
    std::vector<DraftTransaction> drafts_;
};

} // namespace argus
