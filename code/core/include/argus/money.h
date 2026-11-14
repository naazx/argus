#pragma once

#include <string>

#include "argus/types.h"

namespace argus {

Cents parseMoney(const std::string& text);

std::string formatMoney(Cents amount);

} // namespace argus
