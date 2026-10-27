#pragma once

#include <string>

#include "argus/types.h"

namespace argus {

// "125.50" → 12550 копійок. Роздільник — крапка або кома, не більше двох знаків після нього.
// Кидає ValidationError для некоректного запису.
Cents parseMoney(const std::string& text);

// 12550 → "125.50".
std::string formatMoney(Cents amount);

} // namespace argus
