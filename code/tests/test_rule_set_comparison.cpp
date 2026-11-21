#include <doctest/doctest.h>

#include "argus/default_generator.h"
#include "argus/frequency_benchmark.h"
#include "argus/rule_set_comparison.h"

using namespace argus;

TEST_CASE("compareRuleSets: same settings find the same")
{
    const GeneratedData generated = makeDefaultGenerator(7).generate();
    const RuleSetComparison result = compareRuleSets(generated.data, nullptr, RuleSettings(), RuleSettings());

    CHECK(result.suspiciousA == result.suspiciousB);
    CHECK(result.suspiciousBoth == result.suspiciousA);
    CHECK(result.onlyA.empty());
    CHECK(result.onlyB.empty());
    CHECK_FALSE(result.qualityA.has_value());
}

TEST_CASE("compareRuleSets: dropping a rule shows what it alone found")
{
    const GeneratedData generated = makeDefaultGenerator(42).generate();
    RuleSettings withoutDeviation;
    withoutDeviation.deviationEnabled = false;

    const RuleSetComparison result
        = compareRuleSets(generated.data, &generated.labels, RuleSettings(), withoutDeviation);

    CHECK(result.onlyB.empty());
    CHECK_FALSE(result.onlyA.empty());
    CHECK(result.suspiciousBoth + result.onlyA.size() == result.suspiciousA);
    CHECK(result.suspiciousBoth == result.suspiciousB);
    REQUIRE(result.qualityA.has_value());
    REQUIRE(result.qualityB.has_value());
    CHECK(result.qualityB->precision() > result.qualityA->precision());
}

TEST_CASE("FrequencyBenchmark: progress callback can stop the run")
{
    const FrequencyBenchmark benchmark(FrequencyLimits{3, 60}, 4, 1);
    std::size_t calls = 0;
    const auto points = benchmark.measure({100, 200, 300}, [&calls](const BenchmarkPoint& point) {
        ++calls;
        CHECK(point.sameResult);
        return calls < 2;
    });
    CHECK(calls == 2);
    CHECK(points.size() == 2);
}
