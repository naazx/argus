#include "argus/csv_reader.h"

#include <utility>

#include "argus/errors.h"

namespace argus {

namespace {

const std::string kUtf8Bom = "\xEF\xBB\xBF";

std::string trim(const std::string& text)
{
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string::npos)
        return "";
    const auto last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}

std::string joinHeader(const std::vector<std::string>& header)
{
    std::string result;
    for (const auto& column : header)
        result += (result.empty() ? "" : ",") + column;
    return result;
}

} // namespace

CsvReader::CsvReader(const std::filesystem::path& path, std::vector<std::string> expectedHeader)
    : input_(path)
    , fileName_(path.filename().string())
    , header_(std::move(expectedHeader))
{
    if (!input_.is_open())
        throw FileError(path.string(), std::filesystem::exists(path) ? "permission denied" : "file not found");

    std::string line;
    if (!readLine(line)) {
        empty_ = true;
        return;
    }
    if (line.compare(0, kUtf8Bom.size(), kUtf8Bom) == 0)
        line.erase(0, kUtf8Bom.size());

    if (splitLine(line) != header_)
        throw ParseError(fileName_, lineNumber_, "expected header '" + joinHeader(header_) + "'");
}

bool CsvReader::next(CsvRow& row)
{
    std::string line;
    do {
        if (!readLine(line))
            return false;
    } while (trim(line).empty());

    row.line = lineNumber_;
    row.fields = splitLine(line);
    if (row.fields.size() != header_.size())
        throw ParseError(fileName_, lineNumber_,
            "expected " + std::to_string(header_.size()) + " fields, found "
                + std::to_string(row.fields.size()));
    return true;
}

bool CsvReader::readLine(std::string& line)
{
    if (!std::getline(input_, line))
        return false;
    ++lineNumber_;
    if (!line.empty() && line.back() == '\r')
        line.pop_back();
    return true;
}

std::vector<std::string> CsvReader::splitLine(const std::string& line) const
{
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false; // a comma inside quotes is part of the field, "" is one quote
    bool wasQuoted = false;

    const auto finishField = [&] {
        fields.push_back(wasQuoted ? current : trim(current));
        current.clear();
        wasQuoted = false;
    };

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (inQuotes) {
            if (c != '"')
                current += c;
            else if (i + 1 < line.size() && line[i + 1] == '"')
                current += line[++i];
            else
                inQuotes = false;
        } else if (c == '"' && trim(current).empty()) {
            current.clear();
            inQuotes = true;
            wasQuoted = true;
        } else if (c == ',') {
            finishField();
        } else if (!wasQuoted) {
            current += c;
        } else if (c != ' ' && c != '\t') {
            throw ParseError(fileName_, lineNumber_, "unexpected characters after the closing quote");
        }
    }

    if (inQuotes)
        throw ParseError(fileName_, lineNumber_, "unclosed quotes");
    finishField();
    return fields;
}

} // namespace argus
