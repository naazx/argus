#include "argus/money.h"

#include <cctype>

#include "argus/errors.h"

namespace argus {

namespace {

// 15 цифр гривень гарантовано вміщаються в int64 разом із копійками.
constexpr std::size_t kMaxIntegerDigits = 15;

bool isDigit(char c)
{
    return std::isdigit(static_cast<unsigned char>(c)) != 0;
}

} // namespace

Cents parseMoney(const std::string& text)
{
    const auto invalid = [&text] { return ValidationError("некоректна сума «" + text + "»"); };

    std::size_t pos = 0;
    const bool negative = !text.empty() && text[0] == '-';
    if (negative)
        ++pos;

    Cents hryvnias = 0;
    const std::size_t integerStart = pos;
    while (pos < text.size() && isDigit(text[pos]))
        hryvnias = hryvnias * 10 + (text[pos++] - '0');
    const std::size_t integerDigits = pos - integerStart;
    if (integerDigits == 0 || integerDigits > kMaxIntegerDigits)
        throw invalid();

    Cents kopecks = 0;
    if (pos < text.size()) {
        if (text[pos] != '.' && text[pos] != ',')
            throw invalid();
        ++pos;
        const std::size_t fractionDigits = text.size() - pos;
        if (fractionDigits < 1 || fractionDigits > 2)
            throw invalid();
        for (; pos < text.size(); ++pos) {
            if (!isDigit(text[pos]))
                throw invalid();
            kopecks = kopecks * 10 + (text[pos] - '0');
        }
        if (fractionDigits == 1)
            kopecks *= 10; // "125.5" означає 50 копійок, а не 5
    }

    const Cents total = hryvnias * 100 + kopecks;
    return negative ? -total : total;
}

std::string formatMoney(Cents amount)
{
    const bool negative = amount < 0;
    const Cents absolute = negative ? -amount : amount;
    const Cents kopecks = absolute % 100;

    std::string result = negative ? "-" : "";
    result += std::to_string(absolute / 100);
    result += kopecks < 10 ? ".0" : ".";
    result += std::to_string(kopecks);
    return result;
}

} // namespace argus
