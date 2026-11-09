#pragma once

#include <filesystem>
#include <string>

#include "argus/labels.h"
#include "argus/transaction_set.h"

namespace argus {

// Записує набір у ті самі CSV-файли, які читає DatasetLoader: accounts.csv, transactions.csv
// і labels.csv. Тож згенеровані дані можна зберегти, а потім відкрити в застосунку.
class DatasetWriter {
public:
    // Створює папку, якщо її немає. Наявні файли з такими назвами перезаписуються.
    // Кидає FileError, якщо папку не вдалося створити або файл не записався.
    void write(const std::filesystem::path& directory, const TransactionSet& data, const Labels& labels) const;

    // Поле CSV: у лапках, якщо в ньому є кома, лапки, кінець рядка або пробіл на краю;
    // лапки всередині подвоюються. Обернене до того, що робить CsvReader.
    static std::string quote(const std::string& field);

private:
    void writeAccounts(const std::filesystem::path& file, const TransactionSet& data) const;
    void writeTransactions(const std::filesystem::path& file, const TransactionSet& data) const;
    void writeLabels(const std::filesystem::path& file, const Labels& labels) const;
};

} // namespace argus
