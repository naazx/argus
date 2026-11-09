#include "argus/report_writer.h"

#include <cstdio>
#include <fstream>
#include <string>

#include "argus/dataset_writer.h"
#include "argus/datetime.h"
#include "argus/errors.h"
#include "argus/json_value.h"
#include "argus/money.h"

namespace argus {

namespace {

// Транзакція, на якій спрацювало правило. Report зберігає лише id, тож шукаємо в наборі.
const Transaction& transactionOf(const Finding& finding, const TransactionSet& data)
{
    const Transaction* transaction = data.findTransaction(finding.transactionId);
    if (transaction == nullptr)
        throw ValidationError("у звіті є транзакція " + finding.transactionId + ", якої немає в даних");
    return *transaction;
}

std::string lowercase(std::string text)
{
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    }
    return text;
}

} // namespace

void ReportWriter::write(const std::filesystem::path& file, const Report& report, const TransactionSet& data) const
{
    std::ofstream output(file, std::ios::binary);
    if (!output.is_open())
        throw FileError(file.string(), "не вдалося створити файл для запису");
    writeTo(output, report, data); // крок, який робить нащадок
    output.flush();
    if (!output.good())
        throw FileError(file.string(), "помилка запису");
}

std::unique_ptr<ReportWriter> ReportWriter::forFile(const std::filesystem::path& file)
{
    const std::string extension = lowercase(file.extension().string());
    if (extension == ".csv")
        return std::make_unique<CsvReportWriter>();
    if (extension == ".json")
        return std::make_unique<JsonReportWriter>();
    throw ValidationError("невідомий формат звіту «" + extension + "»: підтримуються .csv і .json");
}

void CsvReportWriter::writeTo(std::ostream& out, const Report& report, const TransactionSet& data) const
{
    out << "transaction_id,timestamp,from,to,amount,rule,score,reason\n";
    for (const Finding& finding : report.findings()) {
        const Transaction& t = transactionOf(finding, data);
        char score[16];
        std::snprintf(score, sizeof score, "%.2f", finding.score);
        // quote з DatasetWriter: причина може містити коми й лапки.
        out << DatasetWriter::quote(t.id()) << ',' << formatTimestamp(t.timestamp()) << ','
            << DatasetWriter::quote(t.from()) << ',' << DatasetWriter::quote(t.to()) << ',' << formatMoney(t.amount())
            << ',' << DatasetWriter::quote(finding.ruleName) << ',' << score << ','
            << DatasetWriter::quote(finding.reason) << '\n';
    }
}

void JsonReportWriter::writeTo(std::ostream& out, const Report& report, const TransactionSet& data) const
{
    JsonValue rules = JsonValue::array();
    for (const std::string& name : report.ruleNames()) {
        JsonValue rule = JsonValue::object();
        rule.set("name", name);
        rule.set("hits", report.countFor(name));
        rules.push(rule);
    }

    JsonValue findings = JsonValue::array();
    for (const Finding& finding : report.findings()) {
        const Transaction& t = transactionOf(finding, data);
        JsonValue item = JsonValue::object();
        item.set("transactionId", t.id());
        item.set("timestamp", formatTimestamp(t.timestamp()));
        item.set("from", t.from());
        item.set("to", t.to());
        item.set("amount", formatMoney(t.amount())); // рядком, як і в налаштуваннях: гроші точні
        item.set("rule", finding.ruleName);
        item.set("score", finding.score);
        item.set("reason", finding.reason);
        findings.push(item);
    }

    JsonValue root = JsonValue::object();
    root.set("analyzedTransactions", report.analyzedCount());
    root.set("suspiciousTransactions", report.suspiciousCount());
    root.set("rules", rules);
    root.set("findings", findings);
    out << root.dump();
}

} // namespace argus
