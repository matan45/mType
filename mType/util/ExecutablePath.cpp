#include "ExecutablePath.hpp"

#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <climits>
#include <cstdint>
#include <mach-o/dyld.h>
#else
#include <climits>
#include <unistd.h>
#endif

namespace util
{
    std::optional<std::filesystem::path> executablePath()
    {
#ifdef _WIN32
        // The wide call: a folder name outside the ANSI code page survives.
        std::wstring buffer(MAX_PATH, L'\0');
        while (true)
        {
            const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
            if (length == 0) return std::nullopt;
            if (length < buffer.size())
            {
                buffer.resize(length);
                return std::filesystem::path(buffer);
            }
            buffer.resize(buffer.size() * 2);  // truncated
        }
#elif defined(__APPLE__)
        char buffer[PATH_MAX];
        uint32_t size = sizeof(buffer);
        if (_NSGetExecutablePath(buffer, &size) != 0) return std::nullopt;
        return std::filesystem::path(buffer);
#else
        char buffer[PATH_MAX];
        const ssize_t length = readlink("/proc/self/exe", buffer, sizeof(buffer));
        if (length <= 0) return std::nullopt;
        return std::filesystem::path(std::string(buffer, static_cast<std::size_t>(length)));
#endif
    }
}
