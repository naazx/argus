#include "argus/dataset_writer.h"

#include <algorithm>
#include <fstream>
#include <system_error>
#include <vector>

#include "argus/datetime.h"
#include "argus/errors.h"
#include "argus/money.h"

namespace argus {

namespace {

// Відкриває файл на запис; ofstream закриє його сам у деструкторі (RAII).
std::ofstream openForWriting(const std::filesystem::path& file)
{
    std::ofstream output(file, std::ios::binary);
    if (!output.is_open())
        throw FileError(file.string(), "не вдалося створити файл для запису");
    return output;
}

// Помилку запису (наприклад, скінчилось місце на диску) потік не кидає, а запам'ятовує.
// Тому стан перевіряємо наприкінці.
void requireWritten(std::ofstream& output, const std::filesystem::path& file)
{
    output.flush();
    if (!output.good())
        throw FileError(file.string(), "помилка запису");
}

} // namespace

std::string DatasetWriter::quote(const std::string& field)
{
    const bool needsQuotes = field.find_first_of(",\"\r\n") != std::string::npos
        || (!field.empty() && (field.front() == ' ' || field.back() == ' '));
    if (!needsQuotes)
        return field;

    std::string result = "\"";
    for (const char c : field) {
        if (c == '"')
            result += '"';
        result += c;
    }
    return result + "\"";
}

void DatasetWriter::write(const std::filesystem::path& directory, const TransactionSet& data, const Labels& labels) const
{
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    if (error)
        throw FileError(directory.string(), "не вдалося створити папку: " + error.message());

    writeAccounts(directory / "accounts.csv", data);
    writeTransactions(directory / "transactions.csv", data);
    writeLabels(directory / "labels.csv", labels);
}

void DatasetWriter::writeAccounts(const std::filesystem::path& file, const TransactionSet& data) const
{
    // unordered_map не має порядку; сортуємо, щоб файл був однаковим від запуску до запуску.
    std::vector<const Account*> accounts;
    for (const auto& entry : data.accounts())
        accounts.push_back(&entry.second);
    std::sort(accounts.begin(), accounts.end(), [](const Account* a, const Account* b) { return a->id() < b->id(); });

    std::ofstream output = openForWriting(file);
    output << "id,owner,kind\n";
    for (const Account* account : accounts)
        output << quote(account->id()) << ',' << quote(account->owner()) << ',' << formatAccountKind(account->kind()) << '\n';
    requireWritten(output, file);
}

void DatasetWriter::writeTransactions(const std::filesystem::path& file, const TransactionSet& data) const
{
    std::ofstream output = openForWriting(file);
    output << "id,timestamp,from,to,amount,type\n";
    for (const Transaction& t : data.transactions()) {
        output << quote(t.id()) << ',' << formatTimestamp(t.timestamp()) << ',' << quote(t.from()) << ','
               << quote(t.to()) << ',' << formatMoney(t.amount()) << ',' << formatTransactionType(t.type()) << '\n';
    }
    requireWritten(output, file);
}

void DatasetWriter::writeLabels(const std::filesystem::path& file, const Labels& labels) const
{
    std::vector<std::pair<std::string, std::string>> sorted(labels.all().begin(), labels.all().end());
    std::sort(sorted.begin(), sorted.end());

    std::ofstream output = openForWriting(file);
    output << "transaction_id,scenario\n";
    for (const auto& [id, scenario] : sorted)
        output << quote(id) << ',' << quote(scenario) << '\n';
    requireWritten(output, file);
}

} // namespace argus
