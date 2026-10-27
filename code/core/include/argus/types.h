#pragma once

#include <cstdint>
#include <string>

namespace argus {

using AccountId = std::string;

// Unix-час у секундах (UTC).
using Timestamp = std::int64_t;

// Гроші в копійках: цілі числа не мають похибок округлення, на відміну від double.
using Cents = std::int64_t;

} // namespace argus
