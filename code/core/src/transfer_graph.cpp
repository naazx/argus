#include "argus/transfer_graph.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

namespace argus {

namespace {

constexpr double kPi = 3.14159265358979323846;

void collectCycleRoutes(const Finding& finding, std::vector<std::string>& routes)
{
    if (finding.code == ReasonCode::Cycle && !finding.args.empty())
        routes.push_back(finding.args.front());
    for (const Finding& part : finding.parts)
        collectCycleRoutes(part, routes);
}

} // namespace

TransferGraph::TransferGraph(const TransactionSet& data, const Report* report)
{
    std::map<std::pair<std::size_t, std::size_t>, std::size_t> edgeIndex;
    for (const Transaction& transaction : data.transactions()) {
        if (transaction.type() != TransactionType::Transfer)
            continue;
        const Account* from = data.findAccount(transaction.from());
        const Account* to = data.findAccount(transaction.to());
        if (from == nullptr || to == nullptr)
            continue;
        const std::size_t a = nodeFor(*from);
        const std::size_t b = nodeFor(*to);
        auto [it, added] = edgeIndex.try_emplace({a, b}, edges_.size());
        if (added) {
            edges_.push_back(GraphEdge{a, b});
            ++nodes_[a].degree;
            ++nodes_[b].degree;
        }
        GraphEdge& edge = edges_[it->second];
        ++edge.count;
        edge.total += transaction.amount();
        if (report != nullptr && report->isSuspicious(transaction.id())) {
            edge.suspicious = true;
            nodes_[a].suspicious = nodes_[b].suspicious = true;
        }
    }

    if (report != nullptr) {
        std::vector<std::string> routes;
        for (const Finding& finding : report->findings())
            collectCycleRoutes(finding, routes);
        for (const std::string& route : routes)
            markCycle(route);
    }
}

std::size_t TransferGraph::nodeFor(const Account& account)
{
    auto [it, added] = index_.try_emplace(account.id(), nodes_.size());
    if (added)
        nodes_.push_back(GraphNode{account.id(), account.kind()});
    return it->second;
}

void TransferGraph::markCycle(const std::string& route)
{
    // the route is written as "A → B → C → A"
    const std::string arrow = " → ";
    std::vector<std::size_t> path;
    for (std::size_t start = 0;;) {
        const std::size_t end = route.find(arrow, start);
        if (const auto node = indexOf(route.substr(start, end - start)))
            path.push_back(*node);
        if (end == std::string::npos)
            break;
        start = end + arrow.size();
    }
    for (std::size_t i = 0; i + 1 < path.size(); ++i) {
        nodes_[path[i]].inCycle = true;
        for (GraphEdge& edge : edges_)
            if (edge.from == path[i] && edge.to == path[i + 1])
                edge.inCycle = true;
    }
}

std::optional<std::size_t> TransferGraph::indexOf(const AccountId& id) const
{
    const auto it = index_.find(id);
    return it == index_.end() ? std::nullopt : std::optional<std::size_t>(it->second);
}

void TransferGraph::layout(int iterations)
{
    const std::size_t n = nodes_.size();
    if (n == 0)
        return;

    // start on a circle in node order: no randomness, so the picture is stable
    for (std::size_t i = 0; i < n; ++i) {
        const double angle = 2.0 * kPi * static_cast<double>(i) / static_cast<double>(n);
        nodes_[i].x = 0.5 + 0.4 * std::cos(angle);
        nodes_[i].y = 0.5 + 0.4 * std::sin(angle);
    }

    const double k = std::sqrt(1.0 / static_cast<double>(n)); // ideal distance between nodes
    std::vector<double> dx(n);
    std::vector<double> dy(n);
    for (int step = 0; step < iterations; ++step) {
        std::fill(dx.begin(), dx.end(), 0.0);
        std::fill(dy.begin(), dy.end(), 0.0);
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                const double ddx = nodes_[i].x - nodes_[j].x;
                const double ddy = nodes_[i].y - nodes_[j].y;
                const double distance = std::max(std::hypot(ddx, ddy), 1e-4);
                const double push = k * k / distance; // every pair repels
                dx[i] += ddx / distance * push;
                dy[i] += ddy / distance * push;
                dx[j] -= ddx / distance * push;
                dy[j] -= ddy / distance * push;
            }
        }
        for (const GraphEdge& edge : edges_) {
            const double ddx = nodes_[edge.from].x - nodes_[edge.to].x;
            const double ddy = nodes_[edge.from].y - nodes_[edge.to].y;
            const double distance = std::max(std::hypot(ddx, ddy), 1e-4);
            const double pull = distance * distance / k; // connected nodes attract
            dx[edge.from] -= ddx / distance * pull;
            dy[edge.from] -= ddy / distance * pull;
            dx[edge.to] += ddx / distance * pull;
            dy[edge.to] += ddy / distance * pull;
        }
        const double temperature = 0.1 * (1.0 - static_cast<double>(step) / iterations); // cools down
        for (std::size_t i = 0; i < n; ++i) {
            const double length = std::max(std::hypot(dx[i], dy[i]), 1e-9);
            const double move = std::min(length, temperature);
            nodes_[i].x += dx[i] / length * move;
            nodes_[i].y += dy[i] / length * move;
            nodes_[i].x += (0.5 - nodes_[i].x) * 0.01; // light gravity keeps loose parts near the middle
            nodes_[i].y += (0.5 - nodes_[i].y) * 0.01;
        }
    }

    // fit into the unit square
    const auto [minX, maxX] = std::minmax_element(nodes_.begin(), nodes_.end(), [](auto& a, auto& b) { return a.x < b.x; });
    const auto [minY, maxY] = std::minmax_element(nodes_.begin(), nodes_.end(), [](auto& a, auto& b) { return a.y < b.y; });
    const double left = minX->x;
    const double top = minY->y;
    const double width = std::max(maxX->x - left, 1e-9);
    const double height = std::max(maxY->y - top, 1e-9);
    for (GraphNode& node : nodes_) {
        node.x = n == 1 ? 0.5 : (node.x - left) / width;
        node.y = n == 1 ? 0.5 : (node.y - top) / height;
    }
}

} // namespace argus
