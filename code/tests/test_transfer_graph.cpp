#include <cmath>
#include <memory>

#include <doctest/doctest.h>

#include "argus/analyzer.h"
#include "argus/cycle_rule.h"
#include "argus/transfer_graph.h"

using namespace argus;

namespace {

TransactionSet circle()
{
    TransactionSet data;
    for (const char* id : {"A", "B", "C", "D", "SHOP"})
        data.addAccount(Account(id, id, id[0] == 'S' ? AccountKind::Merchant : AccountKind::Personal));
    data.add(Transaction("T1", 100, "A", "B", 1'000'00, TransactionType::Transfer));
    data.add(Transaction("T2", 200, "B", "C", 1'000'00, TransactionType::Transfer));
    data.add(Transaction("T3", 300, "C", "A", 1'000'00, TransactionType::Transfer));
    data.add(Transaction("T4", 400, "A", "B", 500'00, TransactionType::Transfer));
    data.add(Transaction("T5", 500, "D", "A", 200'00, TransactionType::Transfer));
    data.add(Transaction("T6", 600, "A", "SHOP", 50'00, TransactionType::Payment));
    return data;
}

} // namespace

TEST_CASE("TransferGraph: nodes and edges come from transfers only")
{
    const TransactionSet data = circle();
    const TransferGraph graph(data, nullptr);

    CHECK(graph.nodes().size() == 4); // the shop only receives a payment
    CHECK_FALSE(graph.indexOf("SHOP").has_value());
    REQUIRE(graph.edges().size() == 4);
    const GraphEdge& ab = graph.edges()[0];
    CHECK(graph.nodes()[ab.from].id == "A");
    CHECK(graph.nodes()[ab.to].id == "B");
    CHECK(ab.count == 2);
    CHECK(ab.total == 1'500'00);
}

TEST_CASE("TransferGraph: the cycle found by the rule is marked")
{
    const TransactionSet data = circle();
    Analyzer analyzer;
    analyzer.addRule(std::make_unique<CycleRule>(CycleLimits{5, 3'600}));
    const Report report = analyzer.run(data);
    const TransferGraph graph(data, &report);

    for (const char* id : {"A", "B", "C"})
        CHECK(graph.nodes()[*graph.indexOf(id)].inCycle);
    CHECK_FALSE(graph.nodes()[*graph.indexOf("D")].inCycle);
    std::size_t cycleEdges = 0;
    for (const GraphEdge& edge : graph.edges())
        cycleEdges += edge.inCycle ? 1 : 0;
    CHECK(cycleEdges == 3);
}

TEST_CASE("TransferGraph: layout fits the unit square and is stable")
{
    const TransactionSet data = circle();
    TransferGraph first(data, nullptr);
    TransferGraph second(data, nullptr);
    first.layout(2.0);
    second.layout(2.0);

    for (std::size_t i = 0; i < first.nodes().size(); ++i) {
        const GraphNode& node = first.nodes()[i];
        CHECK(node.x >= 0.0);
        CHECK(node.x <= 1.0);
        CHECK(node.y >= 0.0);
        CHECK(node.y <= 1.0);
        CHECK(node.x == second.nodes()[i].x);
        CHECK(node.y == second.nodes()[i].y);
    }
    CHECK(first.partCount() == 1);
    const GraphNode& a = first.nodes()[0];
    const GraphNode& b = first.nodes()[1];
    CHECK(std::hypot(a.x - b.x, a.y - b.y) > 0.05);
}
