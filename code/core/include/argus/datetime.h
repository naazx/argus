#pragma once

#include <string>

#include "argus/types.h"

namespace argus {

Timestamp parseTimestamp(const std::string& text);

std::string formatTimestamp(Timestamp timestamp);

} // namespace argus
