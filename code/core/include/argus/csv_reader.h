#pragma once

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace argus {

struct CsvRow {
    std::size_t line = 0;
    std::vector<std::string> fields;
};

class CsvReader {
public:
    CsvReader(const std::filesystem::path& path, std::vector<std::string> expectedHeader);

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
