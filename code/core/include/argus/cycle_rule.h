#pragma once

#include <cstddef>
#include <vector>

#include "argus/rule.h"

namespace argus {

// Параметри правила циклів.
struct CycleLimits {
    std::size_t maxLength = 0; // скільки рахунків щонайбільше в колі (від 3)
    Timestamp window = 0;      // за скільки секунд гроші мають обійти коло
};

// Правило циклів: гроші пройшли по колу A → B → C → A за короткий час. Так «відмивають»
// гроші: кожен переказ окремо виглядає звичайно, підозріла лише вся картина.
//
// Перекази — це орієнтований граф: рахунки — вершини, перекази — ребра з часом. Коли приходить
// переказ X → Y, правило шукає в минулих переказах шлях Y → … → X, щоб час ребер зростав
// (гроші не можуть піти далі раніше, ніж прийшли) і все вкладалося у вікно. Пошук — у глибину
// (DFS) з обмеженням довжини: O(b^d), де b — скільки переказів з рахунку у вікні, d — maxLength.
//
// Кола з двох рахунків (A → B → A) не рахуються: повернути борг — звичайна справа.
class CycleRule final : public Rule {
public:
    // Кидає ValidationError, якщо maxLength < 3 або window не додатне.
    explicit CycleRule(CycleLimits limits);

    std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) override;

private:
    // Продовжує шлях path (від Y) переказами, не ранішими за notBefore, поки не дійде до target (X).
    // У разі успіху path закінчується target, а firstTime — час першого переказу кола.
    bool search(const TransactionHistory& history, std::vector<AccountId>& path, const AccountId& target,
        Timestamp notBefore, Timestamp& firstTime) const;

    CycleLimits limits_;
};

} // namespace argus
