#pragma once

#include <string>

namespace argus {

// Одне спрацювання правила на одній транзакції.
// struct, бо це просто набір даних без поведінки і без умов, які треба охороняти.
struct Finding {
    std::string transactionId;
    std::string ruleName;
    double score = 0.0; // наскільки підозріло: від 0 (ледь) до 1 (дуже)
    std::string reason; // пояснення для людини: «4 операції за 60 с, допустимо не більше 3»
};

} // namespace argus
