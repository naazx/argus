#pragma once

#include <cstdint>
#include <string>

namespace argus {

using AccountId = std::string;

using Timestamp = std::int64_t; // seconds since 1970

using Cents = std::int64_t; // amount in cents, no double rounding errors

} // namespace argus
