#pragma once

#include <filesystem>
#include <memory>
#include <ostream>

#include "argus/report.h"
#include "argus/transaction_set.h"

namespace argus {

class ReportWriter {
public:
    virtual ~ReportWriter() = default;

    void write(const std::filesystem::path& file, const Report& report, const TransactionSet& data) const;

    static std::unique_ptr<ReportWriter> forFile(const std::filesystem::path& file);

protected:
    virtual void writeTo(std::ostream& out, const Report& report, const TransactionSet& data) const = 0;
};

class CsvReportWriter final : public ReportWriter {
protected:
    void writeTo(std::ostream& out, const Report& report, const TransactionSet& data) const override;
};

class JsonReportWriter final : public ReportWriter {
protected:
    void writeTo(std::ostream& out, const Report& report, const TransactionSet& data) const override;
};

} // namespace argus
