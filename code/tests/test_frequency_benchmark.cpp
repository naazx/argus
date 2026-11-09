#include <doctest/doctest.h>

#include <vector>

#include "argus/errors.h"
#include "argus/frequency_benchmark.h"

using namespace argus;

TEST_CASE("FrequencyBenchmark: обидва способи дають той самий результат")
{
    const FrequencyBenchmark benchmark({3, 60}, 2, 1);
    const std::vector<BenchmarkPoint> points = benchmark.measure({200, 800});

    REQUIRE(points.size() == 2);
    CHECK(points[0].transactions == 200);
    CHECK(points[1].transactions == 800);
    for (const BenchmarkPoint& point : points) {
        CHECK(point.sameResult);
        CHECK(point.slidingWindowMs >= 0.0);
        CHECK(point.naiveMs >= 0.0);
    }
}

TEST_CASE("FrequencyBenchmark: дані відтворювані")
{
    const FrequencyBenchmark benchmark({3, 60}, 3, 9);
    const TransactionSet a = benchmark.makeData(300);
    const TransactionSet b = benchmark.makeData(300);

    REQUIRE(a.transactionCount() == 300);
    CHECK(a.accounts().size() == 4); // 3 клієнти і магазин
    for (std::size_t i = 0; i < 300; ++i) {
        CHECK(a.transactions()[i].timestamp() == b.transactions()[i].timestamp());
        CHECK(a.transactions()[i].from() == b.transactions()[i].from());
    }
}

TEST_CASE("FrequencyBenchmark: некоректні параметри")
{
    CHECK_THROWS_AS(FrequencyBenchmark({3, 60}, 0, 1), ValidationError);
    CHECK_THROWS_AS(FrequencyBenchmark({0, 60}, 2, 1), ValidationError);
}
