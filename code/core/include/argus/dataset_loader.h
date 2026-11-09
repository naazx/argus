#pragma once

#include <filesystem>
#include <vector>

#include "argus/errors.h"
#include "argus/labels.h"
#include "argus/transaction_set.h"

namespace argus {

struct LoadResult {
    TransactionSet data;
    // Записи, які не вдалося прочитати. Решта даних при цьому завантажена.
    std::vector<ParseError> problems;
};

// Завантажує рахунки й транзакції з CSV-файлів.
//
// accounts.csv:     id,owner,kind
// transactions.csv: id,timestamp,from,to,amount,type
//
// Окремі погані рядки не зупиняють завантаження: вони потрапляють у LoadResult::problems
// з номером рядка, щоб користувач міг їх виправити. Транзакції в файлі можуть іти
// в довільному порядку: перед додаванням вони сортуються за часом.
class DatasetLoader {
public:
    // Кидає FileError, якщо файлу немає, і ParseError, якщо в нього не той заголовок:
    // у цих випадках даних немає взагалі, і продовжувати немає сенсу.
    LoadResult load(const std::filesystem::path& accountsFile,
        const std::filesystem::path& transactionsFile) const;

    // Читає правильні відповіді з labels.csv (transaction_id,scenario). Файл необов'язковий:
    // викликати, лише якщо він є. Погані рядки додаються в problems, як і в load.
    // Кидає FileError, якщо файл не відкривається, і ParseError, якщо в нього не той заголовок.
    Labels loadLabels(const std::filesystem::path& labelsFile, std::vector<ParseError>& problems) const;

private:
    void loadAccounts(const std::filesystem::path& file, LoadResult& result) const;
    void loadTransactions(const std::filesystem::path& file, LoadResult& result) const;
};

} // namespace argus
