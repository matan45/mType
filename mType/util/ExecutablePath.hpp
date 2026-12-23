#pragma once

#include <filesystem>
#include <optional>

namespace util
{
    // The running program's own file, or nullopt when the system does not say.
    std::optional<std::filesystem::path> executablePath();
}
