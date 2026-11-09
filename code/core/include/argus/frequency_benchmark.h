#pragma once

#include <cstddef>
#include <vector>

#include "argus/frequency_rule.h"
#include "argus/transaction_set.h"

namespace argus {

// Один замір: скільки мілісекунд займає аналіз n транзакцій кожним способом.
struct BenchmarkPoint {
    std::size_t transactions = 0;
    double slidingWindowMs = 0.0;
    double naiveMs = 0.0;
    bool sameResult = false; // обидва способи знайшли ті самі транзакції
};

// Порівнює швидкодію FrequencyRule (ковзне вікно) і NaiveFrequencyRule (перегляд історії)
// на однакових даних різного розміру. Це вимога «два способи розв'язання і порівняння».
//
// Дані — оплати з кількох рахунків з випадковими інтервалами; чим менше рахунків, тим довша
// історія кожного і тим помітніша різниця O(1) і O(k). Час міряється разом з Analyzer::run,
// тобто включно зі спільною для обох частиною (наповнення історії), — чесне порівняння
// «як працює в програмі».
class FrequencyBenchmark {
public:
    // Кидає ValidationError, якщо accounts == 0 або limits некоректні.
    FrequencyBenchmark(FrequencyLimits limits, std::size_t accounts, unsigned seed);

    BenchmarkPoint measure(std::size_t transactions) const;
    std::vector<BenchmarkPoint> measure(const std::vector<std::size_t>& sizes) const;

    // Набір для заміру: однаковий для однакових параметрів.
    TransactionSet makeData(std::size_t transactions) const;

private:
    FrequencyLimits limits_;
    std::size_t accounts_;
    unsigned seed_;
};

} // namespace argus
