#pragma once

#include <filesystem>
#include <string>

#include "argus/labels.h"
#include "argus/transaction_set.h"

namespace argus {

class DatasetWriter {
public:
    void write(const std::filesystem::path& directory, const TransactionSet& data, const Labels& labels) const;

    static std::string quote(const std::string& field);

private:
    void writeAccounts(const std::filesystem::path& file, const TransactionSet& data) const;
    void writeTransactions(const std::filesystem::path& file, const TransactionSet& data) const;
    void writeLabels(const std::filesystem::path& file, const Labels& labels) const;
};

} // namespace argus
