#pragma once

#include <optional>
#include <string>

#include "argus/finding.h"
#include "argus/transaction_history.h"

namespace argus {

class Rule {
public:
    explicit Rule(std::string name);
    virtual ~Rule() = default;

    Rule(const Rule&) = delete;
    Rule& operator=(const Rule&) = delete;

    const std::string& name() const noexcept { return name_; }

    virtual std::optional<Finding> inspect(const Transaction& transaction, const TransactionHistory& history) = 0;

    virtual void reset() {}

protected:
    Finding makeFinding(const Transaction& transaction, double score, std::string reason) const;
    Finding makeFinding(const Transaction& transaction, double score, ReasonCode code, std::vector<std::string> args,
        std::vector<Finding> parts = {}) const;

private:
    std::string name_;
};

} // namespace argus
