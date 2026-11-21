#include "argus/cycle_rule.h"

#include <algorithm>
#include <string>

#include "argus/errors.h"

namespace argus {

CycleRule::CycleRule(CycleLimits limits)
    : Rule("Cycle")
    , limits_(limits)
{
    if (limits_.maxLength < 3 || limits_.window <= 0)
        throw ValidationError("the cycle rule needs at least 3 accounts in a cycle and a positive window");
}

std::optional<Finding> CycleRule::inspect(const Transaction& transaction, const TransactionHistory& history)
{
    if (transaction.type() != TransactionType::Transfer)
        return std::nullopt;

    std::vector<AccountId> path{transaction.to()};
    Timestamp firstTime = transaction.timestamp();
    if (!search(history, path, transaction.from(), transaction.timestamp() - limits_.window, firstTime))
        return std::nullopt;

    std::string route = transaction.from();
    for (const AccountId& account : path)
        route += " → " + account;
    const Timestamp duration = transaction.timestamp() - firstTime;

    const double score = 1.0 - 0.5 * static_cast<double>(duration) / static_cast<double>(limits_.window);
    return makeFinding(transaction, score,
        "money went around the cycle " + route + " in " + std::to_string(duration / 60) + " min");
}

// depth-first search with backtracking
bool CycleRule::search(const TransactionHistory& history, std::vector<AccountId>& path, const AccountId& target,
    Timestamp notBefore, Timestamp& firstTime) const
{
    const TransactionHistory::TransactionList& edges = history.outgoing(path.back());

    // history is ordered by time: the first transfer is not earlier than notBefore
    auto it = std::lower_bound(edges.begin(), edges.end(), notBefore,
        [](const Transaction* edge, Timestamp time) { return edge->timestamp() < time; });

    for (; it != edges.end(); ++it) {
        const Transaction& edge = **it;
        if (edge.type() != TransactionType::Transfer)
            continue;
        if (path.size() == 1)
            firstTime = edge.timestamp();

        const AccountId& next = edge.to();
        if (next == target) {
            if (path.size() + 1 >= 3 && path.size() + 1 <= limits_.maxLength) {
                path.push_back(next);
                return true;
            }
            continue;
        }
        if (path.size() + 2 > limits_.maxLength)
            continue;
        if (std::find(path.begin(), path.end(), next) != path.end())
            continue;

        path.push_back(next);
        if (search(history, path, target, edge.timestamp(), firstTime))
            return true;
        path.pop_back();
    }
    return false;
}

} // namespace argus
