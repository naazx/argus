#include "argus/analyzer.h"

#include <utility>

#include "argus/errors.h"

namespace argus {

void Analyzer::addRule(std::unique_ptr<Rule> rule)
{
    if (!rule)
        throw ValidationError("порожнє правило");
    for (const auto& existing : rules_) {
        if (existing->name() == rule->name())
            throw ValidationError("правило «" + rule->name() + "» уже додано");
    }
    rules_.push_back(std::move(rule));
}

Report Analyzer::run(const TransactionSet& data)
{
    std::vector<std::string> names;
    for (const auto& rule : rules_) {
        rule->reset();
        names.push_back(rule->name());
    }
    Report report(std::move(names));

    // seen — минуле на момент поточної транзакції. Наповнюємо його по одній, тому правило
    // фізично не може зазирнути в майбутнє: у data є всі транзакції, а в seen — лише попередні.
    TransactionSet seen;
    for (const auto& entry : data.accounts())
        seen.addAccount(entry.second);

    for (const Transaction& transaction : data.transactions()) {
        for (const auto& rule : rules_) {
            // Поліморфізм: викликається inspect того нащадка, яким правило є насправді.
            if (auto finding = rule->inspect(transaction, seen))
                report.add(std::move(*finding));
        }
        report.countAnalyzedTransaction();
        seen.add(transaction);
    }
    return report;
}

} // namespace argus
