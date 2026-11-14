#include "argus/analyzer.h"

#include <algorithm>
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

void Analyzer::subscribe(AnalysisObserver* observer)
{
    if (observer == nullptr)
        throw ValidationError("порожній спостерігач");
    if (std::find(observers_.begin(), observers_.end(), observer) == observers_.end())
        observers_.push_back(observer);
}

void Analyzer::unsubscribe(AnalysisObserver* observer)
{
    observers_.erase(std::remove(observers_.begin(), observers_.end(), observer), observers_.end());
}

Report Analyzer::run(const TransactionSet& data)
{
    start(data);
    for (const Transaction& transaction : data.transactions())
        feed(transaction);

    Report result = std::move(report_);
    seen_.reset();
    return result;
}

void Analyzer::start(const TransactionSet& data)
{
    std::vector<std::string> names;
    for (const auto& rule : rules_) {
        rule->reset();
        names.push_back(rule->name());
    }
    report_ = Report(std::move(names));

    seen_ = std::make_unique<TransactionSet>();
    for (const auto& entry : data.accounts())
        seen_->addAccount(entry.second);
}

std::vector<Finding> Analyzer::feed(const Transaction& transaction)
{
    if (!seen_)
        throw ValidationError("аналіз не розпочато: спершу викличте start");
    // спершу перевірка: правила з пам'яттю не мають запам'ятати відхилену транзакцію
    seen_->checkCanAdd(transaction);

    std::vector<Finding> findings;
    for (const auto& rule : rules_) {
        if (auto finding = rule->inspect(transaction, *seen_))
            findings.push_back(std::move(*finding));
    }
    for (const Finding& finding : findings)
        report_.add(finding);
    report_.countAnalyzedTransaction();
    // в історію лише після правил — правило не бачить майбутнього
    seen_->add(transaction);

    for (AnalysisObserver* observer : observers_)
        observer->onTransactionAnalyzed(transaction, findings);
    return findings;
}

const Report& Analyzer::liveReport() const
{
    if (!seen_)
        throw ValidationError("аналіз не розпочато: спершу викличте start");
    return report_;
}

} // namespace argus
