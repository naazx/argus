#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "argus/finding.h"

namespace argus {

class Report {
public:
    explicit Report(std::vector<std::string> ruleNames = {});

    void add(Finding finding);
    void countAnalyzedTransaction() noexcept { ++analyzedCount_; }

    const std::vector<Finding>& findings() const noexcept { return findings_; }
    const std::vector<std::string>& ruleNames() const noexcept { return ruleNames_; }
    std::size_t analyzedCount() const noexcept { return analyzedCount_; }

    std::size_t countFor(const std::string& ruleName) const;

    std::vector<const Finding*> findingsFor(const std::string& transactionId) const;
    bool isSuspicious(const std::string& transactionId) const;
    std::size_t suspiciousCount() const noexcept { return byTransaction_.size(); }

private:
    std::vector<std::string> ruleNames_;
    std::vector<Finding> findings_;
    std::unordered_map<std::string, std::size_t> countByRule_;
    std::unordered_map<std::string, std::vector<std::size_t>> byTransaction_;
    std::size_t analyzedCount_ = 0;
};

} // namespace argus
