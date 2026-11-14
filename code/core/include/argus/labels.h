#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace argus {

class Labels {
public:
    void add(std::string transactionId, std::string scenario);

    bool isFraud(const std::string& transactionId) const;
    const std::string& scenarioOf(const std::string& transactionId) const;

    std::size_t count() const noexcept { return scenarioById_.size(); }
    bool empty() const noexcept { return scenarioById_.empty(); }

    const std::unordered_map<std::string, std::string>& all() const noexcept { return scenarioById_; }

private:
    std::unordered_map<std::string, std::string> scenarioById_;
};

} // namespace argus
