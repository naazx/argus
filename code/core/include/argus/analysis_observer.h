#pragma once

#include <vector>

#include "argus/finding.h"
#include "argus/transaction.h"

namespace argus {

class AnalysisObserver {
public:
    virtual ~AnalysisObserver() = default;

    virtual void onTransactionAnalyzed(const Transaction& transaction, const std::vector<Finding>& findings) = 0;
};

} // namespace argus
