#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

namespace argus {

class ArgusError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class ValidationError : public ArgusError {
public:
    using ArgusError::ArgusError;
};

class FileError : public ArgusError {
public:
    FileError(std::string path, const std::string& reason);

    const std::string& path() const noexcept { return path_; }

private:
    std::string path_;
};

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
