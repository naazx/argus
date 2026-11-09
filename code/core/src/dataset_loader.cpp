#include "argus/dataset_loader.h"

#include <algorithm>
#include <utility>

#include "argus/csv_reader.h"
#include "argus/datetime.h"
#include "argus/money.h"

namespace argus {

namespace {

// Транзакція разом з рядком, з якого її прочитано: номер знадобиться,
// якщо вона не пройде перевірку вже під час додавання в набір.
struct ParsedTransaction {
    std::size_t line;
    Transaction transaction;
};

// Читає всі рядки файлу, передаючи кожен у handle. Помилки окремих рядків
// (і від CsvReader, і від ValidationError у handle) збираються в problems.
template <typename Handler>
void forEachRow(CsvReader& reader, std::vector<ParseError>& problems, Handler handle)
{
    CsvRow row;
    std::size_t rowCount = 0;
    while (true) {
        try {
            if (!reader.next(row))
                break;
            ++rowCount;
            handle(row);
        } catch (const ParseError& error) {
            problems.push_back(error);
        } catch (const ValidationError& error) {
            problems.emplace_back(reader.fileName(), row.line, error.what());
        }
    }

    if (reader.empty())
        problems.emplace_back(reader.fileName(), 0, "файл порожній");
    else if (rowCount == 0)
        problems.emplace_back(reader.fileName(), 0, "файл не містить жодного запису");
}

} // namespace

LoadResult DatasetLoader::load(const std::filesystem::path& accountsFile,
    const std::filesystem::path& transactionsFile) const
{
    LoadResult result;
    // Спочатку рахунки: транзакції посилаються на них.
    loadAccounts(accountsFile, result);
    loadTransactions(transactionsFile, result);
    return result;
}

void DatasetLoader::loadAccounts(const std::filesystem::path& file, LoadResult& result) const
{
    CsvReader reader(file, {"id", "owner", "kind"});
    forEachRow(reader, result.problems, [&](const CsvRow& row) {
        result.data.addAccount(Account(row.fields[0], row.fields[1], parseAccountKind(row.fields[2])));
    });
}

void DatasetLoader::loadTransactions(const std::filesystem::path& file, LoadResult& result) const
{
    CsvReader reader(file, {"id", "timestamp", "from", "to", "amount", "type"});
    const std::size_t firstProblem = result.problems.size();

    std::vector<ParsedTransaction> parsed;
    forEachRow(reader, result.problems, [&](const CsvRow& row) {
        const auto& f = row.fields;
        parsed.push_back({row.line,
            Transaction(f[0], parseTimestamp(f[1]), f[2], f[3], parseMoney(f[4]), parseTransactionType(f[5]))});
    });

    // stable_sort зберігає порядок файлу для транзакцій з однаковим часом.
    std::stable_sort(parsed.begin(), parsed.end(), [](const ParsedTransaction& a, const ParsedTransaction& b) {
        return a.transaction.timestamp() < b.transaction.timestamp();
    });

    for (auto& item : parsed) {
        try {
            result.data.add(std::move(item.transaction));
        } catch (const ValidationError& error) {
            result.problems.emplace_back(reader.fileName(), item.line, error.what());
        }
    }

    // Проблеми цього файлу знайдено на двох етапах (читання і додавання), тому
    // впорядковуємо їх за номером рядка.
    std::stable_sort(result.problems.begin() + static_cast<std::ptrdiff_t>(firstProblem), result.problems.end(),
        [](const ParseError& a, const ParseError& b) { return a.line() < b.line(); });
}

Labels DatasetLoader::loadLabels(const std::filesystem::path& labelsFile, std::vector<ParseError>& problems) const
{
    CsvReader reader(labelsFile, {"transaction_id", "scenario"});
    Labels labels;
    forEachRow(reader, problems, [&](const CsvRow& row) { labels.add(row.fields[0], row.fields[1]); });
    return labels;
}

} // namespace argus
