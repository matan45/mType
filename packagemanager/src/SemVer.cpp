#include "SemVer.hpp"
#include <sstream>
#include <algorithm>

namespace packagemanager
{
    SemVer SemVer::parse(const std::string& str)
    {
        SemVer ver;
        size_t pos = 0;
        size_t dotPos;

        dotPos = str.find('.', pos);
        if (dotPos == std::string::npos)
        {
            throw std::runtime_error("Invalid semver: " + str);
        }
        ver.major = std::stoi(str.substr(pos, dotPos - pos));
        pos = dotPos + 1;

        dotPos = str.find('.', pos);
        if (dotPos == std::string::npos)
        {
            throw std::runtime_error("Invalid semver: " + str);
        }
        ver.minor = std::stoi(str.substr(pos, dotPos - pos));
        pos = dotPos + 1;

        // Extract patch — reject pre-release suffixes (e.g., "3-alpha")
        std::string patchStr = str.substr(pos);
        for (char c : patchStr)
        {
            if (c < '0' || c > '9')
            {
                throw std::runtime_error(
                    "Invalid semver (three numbers, pre-release suffixes not supported): " + str);
            }
        }
        ver.patch = std::stoi(patchStr);

        return ver;
    }

    std::string SemVer::toString() const
    {
        return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch);
    }

    bool SemVer::operator==(const SemVer& other) const
    {
        return major == other.major && minor == other.minor && patch == other.patch;
    }

    bool SemVer::operator!=(const SemVer& other) const
    {
        return !(*this == other);
    }

    bool SemVer::operator<(const SemVer& other) const
    {
        if (major != other.major) return major < other.major;
        if (minor != other.minor) return minor < other.minor;
        return patch < other.patch;
    }

    bool SemVer::operator<=(const SemVer& other) const
    {
        return *this == other || *this < other;
    }

    bool SemVer::operator>(const SemVer& other) const
    {
        return other < *this;
    }

    bool SemVer::operator>=(const SemVer& other) const
    {
        return *this == other || *this > other;
    }
}
