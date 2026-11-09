#include "argus/cycle_rule.h"

#include <algorithm>
#include <string>

#include "argus/errors.h"

namespace argus {

CycleRule::CycleRule(CycleLimits limits)
    : Rule("Цикл")
    , limits_(limits)
{
    if (limits_.maxLength < 3 || limits_.window <= 0)
        throw ValidationError("для правила циклів потрібні щонайменше 3 рахунки в колі і додатне вікно");
}

std::optional<Finding> CycleRule::inspect(const Transaction& transaction, const TransactionHistory& history)
{
    if (transaction.type() != TransactionType::Transfer)
        return std::nullopt;

    // Поточний переказ X → Y може замкнути коло, якщо раніше гроші вже пройшли Y → … → X.
    std::vector<AccountId> path{transaction.to()};
    Timestamp firstTime = transaction.timestamp();
    if (!search(history, path, transaction.from(), transaction.timestamp() - limits_.window, firstTime))
        return std::nullopt;

    // path = Y … X; для людини показуємо коло з поточного переказу: X → Y → … → X.
    std::string route = transaction.from();
    for (const AccountId& account : path)
        route += " → " + account;
    const Timestamp duration = transaction.timestamp() - firstTime;

    // Чим швидше гроші обійшли коло, тим підозріліше: миттєво — 1, за все вікно — 0.5.
    const double score = 1.0 - 0.5 * static_cast<double>(duration) / static_cast<double>(limits_.window);
    return makeFinding(transaction, score,
        "гроші пройшли по колу " + route + " за " + std::to_string(duration / 60) + " хв");
}

bool CycleRule::search(const TransactionHistory& history, std::vector<AccountId>& path, const AccountId& target,
    Timestamp notBefore, Timestamp& firstTime) const
{
    const TransactionHistory::TransactionList& edges = history.outgoing(path.back());

    // Історія рахунку впорядкована за часом, тому перший підходящий переказ знаходимо
    // двійковим пошуком за O(log k), а не переглядаємо все від початку.
    auto it = std::lower_bound(edges.begin(), edges.end(), notBefore,
        [](const Transaction* edge, Timestamp time) { return edge->timestamp() < time; });

    for (; it != edges.end(); ++it) {
        const Transaction& edge = **it;
        if (edge.type() != TransactionType::Transfer)
            continue;
        if (path.size() == 1)
            firstTime = edge.timestamp();

        const AccountId& next = edge.to();
        // Рахунків у колі буде path.size() + 1. Менше 3 — це повернення боргу, не цикл.
        if (next == target) {
            if (path.size() + 1 >= 3 && path.size() + 1 <= limits_.maxLength) {
                path.push_back(next);
                return true;
            }
            continue;
        }
        // Після next ще треба дійти до target: якщо на це не лишилось місця, далі не йдемо.
        if (path.size() + 2 > limits_.maxLength)
            continue;
        // Простий цикл: кожен рахунок не більше одного разу.
        if (std::find(path.begin(), path.end(), next) != path.end())
            continue;

        path.push_back(next);
        if (search(history, path, target, edge.timestamp(), firstTime))
            return true;
        path.pop_back(); // тупик — повертаємось і пробуємо наступне ребро (backtracking)
    }
    return false;
}

} // namespace argus
