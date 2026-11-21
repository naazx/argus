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
    std::size_t part = 0; // connected part after layout(); 0 is the biggest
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
    std::size_t partCount() const noexcept { return partCount_; }

    // Force-directed layout (Fruchterman–Reingold); the same graph always gets the same picture.
    // aspect = width / height of the picture, so that shapes are not stretched when drawn.
    void layout(double aspect = 1.0, int iterations = 300);

private:
    std::size_t nodeFor(const Account& account);
    void markCycle(const std::string& route);
    void placeParts(const std::vector<std::vector<std::size_t>>& parts, double aspect);
    void layoutPart(const std::vector<std::size_t>& members, int iterations);
    void placePart(const std::vector<std::size_t>& members, double left, double top, double width, double height);

    std::vector<GraphNode> nodes_;
    std::vector<GraphEdge> edges_;
    std::unordered_map<AccountId, std::size_t> index_;
    std::size_t partCount_ = 0;
};

} // namespace argus
