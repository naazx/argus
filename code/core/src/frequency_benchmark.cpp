#include "argus/frequency_benchmark.h"

#include <chrono>
#include <memory>
#include <random>
#include <string>

#include "argus/analyzer.h"
#include "argus/errors.h"
#include "argus/naive_frequency_rule.h"

namespace argus {

namespace {

double timeRun(Analyzer& analyzer, const TransactionSet& data, Report& out)
{
    const auto start = std::chrono::steady_clock::now();
    out = analyzer.run(data);
    const auto finish = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(finish - start).count();
}

bool sameTransactions(const Report& a, const Report& b)
{
    if (a.findings().size() != b.findings().size())
        return false;
    for (std::size_t i = 0; i < a.findings().size(); ++i) {
        if (a.findings()[i].transactionId != b.findings()[i].transactionId)
            return false;
    }
    return true;
}

} // namespace

FrequencyBenchmark::FrequencyBenchmark(FrequencyLimits limits, std::size_t accounts, unsigned seed)
    : limits_(limits)
    , accounts_(accounts)
    , seed_(seed)
{
    validateFrequencyLimits(limits_);
    if (accounts_ == 0)
        throw ValidationError("the benchmark needs at least one account");
}

TransactionSet FrequencyBenchmark::makeData(std::size_t transactions) const
{
    std::mt19937 random(seed_);
    std::uniform_int_distribution<std::size_t> account(1, accounts_);
    std::uniform_int_distribution<int> gap(0, 30);

    TransactionSet data;
    data.addAccount(Account("SHOP", "Shop", AccountKind::Merchant));
    for (std::size_t i = 1; i <= accounts_; ++i)
        data.addAccount(Account("A" + std::to_string(i), "Customer " + std::to_string(i), AccountKind::Personal));

    Timestamp time = 0;
    for (std::size_t i = 0; i < transactions; ++i) {
        time += gap(random);
        data.add(Transaction("B" + std::to_string(i), time, "A" + std::to_string(account(random)), "SHOP", 100,
            TransactionType::Payment));
    }
    return data;
}

BenchmarkPoint FrequencyBenchmark::measure(std::size_t transactions) const
{
    const TransactionSet data = makeData(transactions);

    Analyzer sliding;
    sliding.addRule(std::make_unique<FrequencyRule>(limits_));
    Analyzer naive;
    naive.addRule(std::make_unique<NaiveFrequencyRule>(limits_));

    Report slidingReport;
    Report naiveReport;
    BenchmarkPoint point;
    point.transactions = transactions;
    point.slidingWindowMs = timeRun(sliding, data, slidingReport);
    point.naiveMs = timeRun(naive, data, naiveReport);
    point.sameResult = sameTransactions(slidingReport, naiveReport);
    return point;
}

std::vector<BenchmarkPoint> FrequencyBenchmark::measure(const std::vector<std::size_t>& sizes) const
{
    return measure(sizes, [](const BenchmarkPoint&) { return true; });
}

std::vector<BenchmarkPoint> FrequencyBenchmark::measure(
    const std::vector<std::size_t>& sizes, const std::function<bool(const BenchmarkPoint&)>& onPoint) const
{
    std::vector<BenchmarkPoint> points;
    for (const std::size_t size : sizes) {
        points.push_back(measure(size));
        if (!onPoint(points.back()))
            break;
    }
    return points;
}

} // namespace argus
