#pragma once

#include <cstddef>
#include <optional>
#include <unordered_map>
#include <vector>

#include "argus/report.h"
#include "argus/transaction_set.h"

namespace argus {

struct GraphNode {
    AccountId id;
    AccountKind kind = AccountKind::Personal;
    double x = 0.0; // position in the unit square after layout()
    double y = 0.0;
    std::size_t degree = 0;
    bool suspicious = false; // takes part in a suspicious transfer
    bool inCycle = false;
};

struct GraphEdge {
    std::size_t from = 0; // node indexes
    std::size_t to = 0;
    std::size_t count = 0;
    Cents total = 0;
    bool suspicious = false;
    bool inCycle = false; // part of a cycle found by the cycle rule
};

// Accounts connected by transfers, with what the analysis found on them.
class TransferGraph {
public:
    TransferGraph(const TransactionSet& data, const Report* report);

    const std::vector<GraphNode>& nodes() const noexcept { return nodes_; }
    const std::vector<GraphEdge>& edges() const noexcept { return edges_; }
    std::optional<std::size_t> indexOf(const AccountId& id) const;

    // Force-directed layout (Fruchterman–Reingold); the same graph always gets the same picture.
    void layout(int iterations = 300);

private:
    std::size_t nodeFor(const Account& account);
    void markCycle(const std::string& route);

    std::vector<GraphNode> nodes_;
    std::vector<GraphEdge> edges_;
    std::unordered_map<AccountId, std::size_t> index_;
};

} // namespace argus
