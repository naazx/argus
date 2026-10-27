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
        throw FileError(path.string(), std::filesystem::exists(path) ? "немає доступу" : "файл не знайдено");

    std::string line;
    if (!readLine(line)) {
        empty_ = true;
        return;
    }
    if (line.compare(0, kUtf8Bom.size(), kUtf8Bom) == 0)
        line.erase(0, kUtf8Bom.size());

    if (splitLine(line) != header_)
        throw ParseError(fileName_, lineNumber_, "очікувався заголовок «" + joinHeader(header_) + "»");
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
            "очікувалось полів: " + std::to_string(header_.size()) + ", знайдено: "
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

// Скінченний автомат з двома станами: «всередині лапок» і «поза лапками».
// Кома поза лапками закінчує поле; всередині лапок вона є звичайним символом,
// а дві лапки поспіль ("") означають одну лапку в тексті.
std::vector<std::string> CsvReader::splitLine(const std::string& line) const
{
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;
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
            throw ParseError(fileName_, lineNumber_, "зайві символи після закривальної лапки");
        }
    }

    if (inQuotes)
        throw ParseError(fileName_, lineNumber_, "лапки не закриті");
    finishField();
    return fields;
}

} // namespace argus
