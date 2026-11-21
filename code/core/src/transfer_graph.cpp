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

void TransferGraph::layout(double aspect, int iterations)
{
    // connected parts are laid out one by one: one big picture would push the small ones into the corners
    std::vector<std::vector<std::size_t>> parts;
    std::vector<int> part(nodes_.size(), -1);
    std::vector<std::vector<std::size_t>> neighbours(nodes_.size());
    for (const GraphEdge& edge : edges_) {
        neighbours[edge.from].push_back(edge.to);
        neighbours[edge.to].push_back(edge.from);
    }
    for (std::size_t start = 0; start < nodes_.size(); ++start) {
        if (part[start] != -1)
            continue;
        parts.emplace_back();
        std::vector<std::size_t> stack{start};
        part[start] = static_cast<int>(parts.size() - 1);
        while (!stack.empty()) {
            const std::size_t node = stack.back();
            stack.pop_back();
            parts.back().push_back(node);
            for (const std::size_t next : neighbours[node]) {
                if (part[next] == -1) {
                    part[next] = part[start];
                    stack.push_back(next);
                }
            }
        }
    }
    std::stable_sort(parts.begin(), parts.end(), [](const auto& a, const auto& b) { return a.size() > b.size(); });
    partCount_ = parts.size();
    for (std::size_t p = 0; p < parts.size(); ++p)
        for (const std::size_t node : parts[p])
            nodes_[node].part = p;

    for (const auto& members : parts)
        layoutPart(members, iterations);

    // the biggest part takes the left of the picture, the others share a grid on the right
    // placed in an aspect × 1 box, then x is divided by aspect: the unit square is stretched back when drawn
    aspect = std::max(aspect, 0.1);
    if (parts.size() == 1) {
        placePart(parts[0], 0.0, 0.0, aspect, 1.0);
    } else {
        placeParts(parts, aspect);
    }
    for (GraphNode& node : nodes_)
        node.x /= aspect;
}

void TransferGraph::placeParts(const std::vector<std::vector<std::size_t>>& parts, double aspect)
{
    placePart(parts[0], 0.0, 0.0, 0.6 * aspect, 1.0);
    const std::size_t rest = parts.size() - 1;
    const auto columns = static_cast<std::size_t>(std::ceil(std::sqrt(static_cast<double>(rest) / 2.0)));
    const std::size_t rows = (rest + columns - 1) / columns;
    const double cellWidth = 0.36 * aspect / static_cast<double>(columns);
    const double cellHeight = 1.0 / static_cast<double>(rows);
    for (std::size_t i = 0; i < rest; ++i) {
        const double left = 0.64 * aspect + static_cast<double>(i % columns) * cellWidth;
        const double top = static_cast<double>(i / columns) * cellHeight;
        placePart(parts[i + 1], left, top, cellWidth, cellHeight);
    }
}

void TransferGraph::layoutPart(const std::vector<std::size_t>& members, int iterations)
{
    const std::size_t n = members.size();
    // start on a circle in node order: no randomness, so the picture is stable
    for (std::size_t i = 0; i < n; ++i) {
        const double angle = 2.0 * kPi * static_cast<double>(i) / static_cast<double>(n);
        nodes_[members[i]].x = 0.5 + 0.4 * std::cos(angle);
        nodes_[members[i]].y = 0.5 + 0.4 * std::sin(angle);
    }
    if (n < 3)
        return;

    std::vector<std::size_t> local(nodes_.size(), n);
    for (std::size_t i = 0; i < n; ++i)
        local[members[i]] = i;

    const double k = std::sqrt(1.0 / static_cast<double>(n)); // ideal distance between nodes
    std::vector<double> dx(n);
    std::vector<double> dy(n);
    for (int step = 0; step < iterations; ++step) {
        std::fill(dx.begin(), dx.end(), 0.0);
        std::fill(dy.begin(), dy.end(), 0.0);
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                const double ddx = nodes_[members[i]].x - nodes_[members[j]].x;
                const double ddy = nodes_[members[i]].y - nodes_[members[j]].y;
                const double distance = std::max(std::hypot(ddx, ddy), 1e-4);
                const double push = k * k / distance; // every pair repels
                dx[i] += ddx / distance * push;
                dy[i] += ddy / distance * push;
                dx[j] -= ddx / distance * push;
                dy[j] -= ddy / distance * push;
            }
        }
        for (const GraphEdge& edge : edges_) {
            const std::size_t a = local[edge.from];
            const std::size_t b = local[edge.to];
            if (a == n || b == n)
                continue;
            const double ddx = nodes_[edge.from].x - nodes_[edge.to].x;
            const double ddy = nodes_[edge.from].y - nodes_[edge.to].y;
            const double distance = std::max(std::hypot(ddx, ddy), 1e-4);
            const double pull = distance * distance / k; // connected nodes attract
            dx[a] -= ddx / distance * pull;
            dy[a] -= ddy / distance * pull;
            dx[b] += ddx / distance * pull;
            dy[b] += ddy / distance * pull;
        }
        const double temperature = 0.1 * (1.0 - static_cast<double>(step) / iterations); // cools down
        for (std::size_t i = 0; i < n; ++i) {
            GraphNode& node = nodes_[members[i]];
            const double length = std::max(std::hypot(dx[i], dy[i]), 1e-9);
            const double move = std::min(length, temperature);
            node.x += dx[i] / length * move;
            node.y += dy[i] / length * move;
        }
    }
}

void TransferGraph::placePart(const std::vector<std::size_t>& members, double left, double top, double width, double height)
{
    double minX = 1e9;
    double maxX = -1e9;
    double minY = 1e9;
    double maxY = -1e9;
    for (const std::size_t i : members) {
        minX = std::min(minX, nodes_[i].x);
        maxX = std::max(maxX, nodes_[i].x);
        minY = std::min(minY, nodes_[i].y);
        maxY = std::max(maxY, nodes_[i].y);
    }
    // keep the shape: the same scale on both axes, centred in the cell, with a little padding
    const double padding = members.size() > 8 ? 0.08 : 0.5; // small parts get room for their frame
    const double spanX = std::max(maxX - minX, 1e-9);
    const double spanY = std::max(maxY - minY, 1e-9);
    const double scale = std::min(width * (1 - padding) / spanX, height * (1 - padding) / spanY);
    const double offsetX = left + (width - spanX * scale) / 2.0;
    const double offsetY = top + (height - spanY * scale) / 2.0;
    for (const std::size_t i : members) {
        nodes_[i].x = offsetX + (nodes_[i].x - minX) * scale;
        nodes_[i].y = offsetY + (nodes_[i].y - minY) * scale;
    }
}

} // namespace argus
