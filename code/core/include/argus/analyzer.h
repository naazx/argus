#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "argus/analysis_observer.h"
#include "argus/report.h"
#include "argus/rule.h"
#include "argus/transaction_set.h"

namespace argus {

class Analyzer {
public:
    Analyzer() = default;
    Analyzer(Analyzer&&) = default;
    Analyzer& operator=(Analyzer&&) = default;

    void addRule(std::unique_ptr<Rule> rule);
    std::size_t ruleCount() const noexcept { return rules_.size(); }

    void subscribe(AnalysisObserver* observer);
    void unsubscribe(AnalysisObserver* observer);

    Report run(const TransactionSet& data);

    void start(const TransactionSet& data);
    std::vector<Finding> feed(const Transaction& transaction);

    bool isStarted() const noexcept { return seen_ != nullptr; }
    const Report& liveReport() const;

private:
    std::vector<std::unique_ptr<Rule>> rules_;
    std::vector<AnalysisObserver*> observers_; // not owned

    std::unique_ptr<TransactionSet> seen_; // only transactions already checked
    Report report_;
};

} // namespace argus
