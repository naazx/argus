#pragma once

#include <string>

#include "argus/types.h"

namespace argus {

// Розбирає час у форматі "YYYY-MM-DD HH:MM:SS" (UTC).
// Кидає ValidationError, якщо формат порушено або дати не існує (напр. 2023-02-29).
Timestamp parseTimestamp(const std::string& text);

// Зворотне перетворення: Timestamp → "YYYY-MM-DD HH:MM:SS".
std::string formatTimestamp(Timestamp timestamp);

} // namespace argus
