#pragma once

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace argus {

// Один рядок CSV разом із його номером у файлі (для повідомлень про помилки).
struct CsvRow {
    std::size_t line = 0;
    std::vector<std::string> fields;
};

// Читає CSV-файл з обов'язковим рядком заголовка, по одному запису.
// Підтримує поля в лапках ("Коваль, Петро"), подвоєні лапки всередині них,
// кінці рядків Windows (\r\n) і UTF-8 BOM, який додає Excel.
// Поля в лапках не можуть займати кілька рядків.
class CsvReader {
public:
    // Кидає FileError, якщо файл не відкривається, і ParseError, якщо заголовок не той.
    // Порожній файл (навіть без заголовка) не є помилкою: див. empty().
    CsvReader(const std::filesystem::path& path, std::vector<std::string> expectedHeader);

    // Читає наступний непорожній рядок у row. Повертає false, коли файл закінчився.
    // Кидає ParseError, якщо лапки не закриті або кількість полів не збігається з заголовком;
    // після цього читання можна продовжувати з наступного рядка.
    bool next(CsvRow& row);

    bool empty() const noexcept { return empty_; }
    const std::string& fileName() const noexcept { return fileName_; }

private:
    std::vector<std::string> splitLine(const std::string& line) const;
    bool readLine(std::string& line);

    std::ifstream input_;
    std::string fileName_;
    std::vector<std::string> header_;
    std::size_t lineNumber_ = 0;
    bool empty_ = false;
};

} // namespace argus
