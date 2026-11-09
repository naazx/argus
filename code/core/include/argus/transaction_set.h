#pragma once

#include <deque>
#include <string>
#include <unordered_map>

#include "argus/transaction_history.h"

namespace argus {

// Набір рахунків і транзакцій. Володіє даними та будує індекси для швидкого пошуку
// історії рахунку: outgoing(id) працює за O(1), без перегляду всіх транзакцій.
class TransactionSet final : public TransactionHistory {
public:
    TransactionSet() = default;

    // Індекси зберігають вказівники на елементи transactions_. Після копіювання вони
    // вказували б на оригінал, тому копіювання заборонене. Переміщення безпечне:
    // std::deque передає свої елементи новому об'єкту, не переносячи їх у пам'яті.
    TransactionSet(const TransactionSet&) = delete;
    TransactionSet& operator=(const TransactionSet&) = delete;
    TransactionSet(TransactionSet&&) = default;
    TransactionSet& operator=(TransactionSet&&) = default;

    // Кидає ValidationError, якщо рахунок з таким id уже є.
    void addAccount(Account account);

    // Транзакції додаються в порядку часу, як у реальному потоці операцій.
    // Кидає ValidationError, якщо id повторюється, рахунок невідомий
    // або час менший за час попередньої транзакції.
    void add(Transaction transaction);

    // Ті самі перевірки, що в add, але без додавання. Потрібна живому режиму Analyzer:
    // перевірити транзакцію ДО того, як її побачать правила.
    void checkCanAdd(const Transaction& transaction) const;

    // nullptr, якщо транзакції з таким id немає. O(1).
    const Transaction* findTransaction(const std::string& id) const;

    const Account* findAccount(const AccountId& id) const override;
    const TransactionList& outgoing(const AccountId& id) const override;
    const TransactionList& incoming(const AccountId& id) const override;
    std::size_t transactionCount() const override { return transactions_.size(); }

    const std::deque<Transaction>& transactions() const noexcept { return transactions_; }
    const std::unordered_map<AccountId, Account>& accounts() const noexcept { return accounts_; }

private:
    void requireKnownAccount(const AccountId& id, const Transaction& transaction) const;
    static const TransactionList& listOrEmpty(
        const std::unordered_map<AccountId, TransactionList>& index, const AccountId& id);

    // std::deque, а не std::vector: при додаванні в кінець deque не переносить
    // наявні елементи, тому вказівники в індексах лишаються дійсними.
    std::deque<Transaction> transactions_;
    std::unordered_map<AccountId, Account> accounts_;
    std::unordered_map<AccountId, TransactionList> outgoing_;
    std::unordered_map<AccountId, TransactionList> incoming_;
    std::unordered_map<std::string, const Transaction*> byId_; // id → транзакція в transactions_
};

} // namespace argus
