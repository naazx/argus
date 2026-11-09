#pragma once

#include <vector>

#include "argus/finding.h"
#include "argus/transaction.h"

namespace argus {

// Інтерфейс спостерігача (патерн Observer): Analyzer повідомляє про кожну проаналізовану
// транзакцію всіх, хто підписався. Analyzer не знає, хто це — вікно, лог чи тест, і не залежить
// від Qt: вікно просто реалізує цей інтерфейс.
class AnalysisObserver {
public:
    virtual ~AnalysisObserver() = default;

    // Викликається після кожної транзакції; findings порожній, якщо жодне правило не спрацювало.
    virtual void onTransactionAnalyzed(const Transaction& transaction, const std::vector<Finding>& findings) = 0;
};

} // namespace argus
