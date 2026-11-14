#pragma once

#include <cstdint>
#include <string>

namespace argus {

using AccountId = std::string;

using Timestamp = std::int64_t; // секунди від 1970 р.

using Cents = std::int64_t; // сума в копійках, без похибок double

} // namespace argus
