#pragma once

#include <filesystem>
#include <vector>

#include "argus/errors.h"
#include "argus/labels.h"
#include "argus/transaction_set.h"

namespace argus {

struct LoadResult {
    TransactionSet data;
    std::vector<ParseError> problems;
};

class DatasetLoader {
public:
    LoadResult load(const std::filesystem::path& accountsFile,
        const std::filesystem::path& transactionsFile) const;

    Labels loadLabels(const std::filesystem::path& labelsFile, std::vector<ParseError>& problems) const;

private:
    void loadAccounts(const std::filesystem::path& file, LoadResult& result) const;
    void loadTransactions(const std::filesystem::path& file, LoadResult& result) const;
};

} // namespace argus
