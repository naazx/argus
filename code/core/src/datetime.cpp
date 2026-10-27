#include "argus/datetime.h"

#include <cctype>
#include <cstdio>

#include "argus/errors.h"

namespace argus {

namespace {

constexpr Timestamp kSecondsPerDay = 86'400;

struct CivilDate {
    std::int64_t year;
    unsigned month;
    unsigned day;
};

bool isLeapYear(std::int64_t year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

unsigned daysInMonth(std::int64_t year, unsigned month)
{
    static constexpr unsigned kDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return month == 2 && isLeapYear(year) ? 29 : kDays[month - 1];
}

// Кількість днів від 1970-01-01 до заданої дати (алгоритм Говарда Хіннанта).
// Рік вважається таким, що починається з березня: тоді 29 лютого — останній день року,
// і довжини місяців повторюються з періодом 5 місяців, що дає формулу (153·m + 2) / 5.
std::int64_t daysFromCivil(CivilDate date)
{
    const std::int64_t year = date.month <= 2 ? date.year - 1 : date.year;
    const std::int64_t era = (year >= 0 ? year : year - 399) / 400;
    const auto yearOfEra = static_cast<unsigned>(year - era * 400);
    const unsigned shiftedMonth = date.month > 2 ? date.month - 3 : date.month + 9;
    const unsigned dayOfYear = (153 * shiftedMonth + 2) / 5 + date.day - 1;
    const unsigned dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
    return era * 146'097 + static_cast<std::int64_t>(dayOfEra) - 719'468;
}

// Обернена до daysFromCivil.
CivilDate civilFromDays(std::int64_t days)
{
    days += 719'468;
    const std::int64_t era = (days >= 0 ? days : days - 146'096) / 146'097;
    const auto dayOfEra = static_cast<unsigned>(days - era * 146'097);
    const unsigned yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36'524 - dayOfEra / 146'096) / 365;
    const unsigned dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
    const unsigned shiftedMonth = (5 * dayOfYear + 2) / 153;
    const unsigned day = dayOfYear - (153 * shiftedMonth + 2) / 5 + 1;
    const unsigned month = shiftedMonth < 10 ? shiftedMonth + 3 : shiftedMonth - 9;
    const std::int64_t year = static_cast<std::int64_t>(yearOfEra) + era * 400 + (month <= 2 ? 1 : 0);
    return {year, month, day};
}

// Читає рівно count цифр, починаючи з позиції pos.
unsigned readDigits(const std::string& text, std::size_t pos, std::size_t count)
{
    unsigned value = 0;
    for (std::size_t i = pos; i < pos + count; ++i) {
        if (!std::isdigit(static_cast<unsigned char>(text[i])))
            throw ValidationError("некоректний час «" + text + "», очікується YYYY-MM-DD HH:MM:SS");
        value = value * 10 + static_cast<unsigned>(text[i] - '0');
    }
    return value;
}

} // namespace

Timestamp parseTimestamp(const std::string& text)
{
    // YYYY-MM-DD HH:MM:SS
    // 0123456789012345678
    const bool separatorsOk = text.size() == 19 && text[4] == '-' && text[7] == '-' && text[10] == ' '
        && text[13] == ':' && text[16] == ':';
    if (!separatorsOk)
        throw ValidationError("некоректний час «" + text + "», очікується YYYY-MM-DD HH:MM:SS");

    const CivilDate date{readDigits(text, 0, 4), readDigits(text, 5, 2), readDigits(text, 8, 2)};
    const unsigned hour = readDigits(text, 11, 2);
    const unsigned minute = readDigits(text, 14, 2);
    const unsigned second = readDigits(text, 17, 2);

    if (date.month < 1 || date.month > 12 || date.day < 1 || date.day > daysInMonth(date.year, date.month))
        throw ValidationError("дати «" + text.substr(0, 10) + "» не існує");
    if (hour > 23 || minute > 59 || second > 59)
        throw ValidationError("часу «" + text.substr(11) + "» не існує");

    return daysFromCivil(date) * kSecondsPerDay + hour * 3600 + minute * 60 + second;
}

std::string formatTimestamp(Timestamp timestamp)
{
    // Ділення з округленням вниз, щоб час до 1970 року теж форматувався правильно.
    std::int64_t days = timestamp / kSecondsPerDay;
    std::int64_t secondsOfDay = timestamp % kSecondsPerDay;
    if (secondsOfDay < 0) {
        secondsOfDay += kSecondsPerDay;
        --days;
    }

    const CivilDate date = civilFromDays(days);
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%04lld-%02u-%02u %02lld:%02lld:%02lld",
        static_cast<long long>(date.year), date.month, date.day,
        static_cast<long long>(secondsOfDay / 3600), static_cast<long long>(secondsOfDay / 60 % 60),
        static_cast<long long>(secondsOfDay % 60));
    return buffer;
}

} // namespace argus
