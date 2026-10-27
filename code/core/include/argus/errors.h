#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

namespace argus {

// Базовий клас усіх помилок Argus: дозволяє зловити будь-яку з них одним catch.
class ArgusError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Дані порушують правила предметної області: від'ємна сума, невідомий рахунок тощо.
class ValidationError : public ArgusError {
public:
    using ArgusError::ArgusError;
};

// Файл не вдалося відкрити.
class FileError : public ArgusError {
public:
    FileError(std::string path, const std::string& reason);

    const std::string& path() const noexcept { return path_; }

private:
    std::string path_;
};

// Помилка в конкретному рядку файлу. line == 0 означає файл загалом.
class ParseError : public ArgusError {
public:
    ParseError(std::string file, std::size_t line, std::string reason);

    const std::string& file() const noexcept { return file_; }
    std::size_t line() const noexcept { return line_; }
    const std::string& reason() const noexcept { return reason_; }

private:
    std::string file_;
    std::size_t line_;
    std::string reason_;
};

} // namespace argus
