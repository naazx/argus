#include "argus/errors.h"

#include <utility>

namespace argus {

namespace {

std::string describeLocation(const std::string& file, std::size_t line, const std::string& reason)
{
    if (line == 0)
        return file + ": " + reason;
    return file + ":" + std::to_string(line) + ": " + reason;
}

} // namespace

FileError::FileError(std::string path, const std::string& reason)
    : ArgusError("не вдалося відкрити «" + path + "»: " + reason)
    , path_(std::move(path))
{
}

ParseError::ParseError(std::string file, std::size_t line, std::string reason)
    : ArgusError(describeLocation(file, line, reason))
    , file_(std::move(file))
    , line_(line)
    , reason_(std::move(reason))
{
}

} // namespace argus
