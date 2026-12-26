#pragma once
#include <string>
#include <stdexcept>

namespace packagemanager
{
    struct SemVer
    {
        int major = 0;
        int minor = 0;
        int patch = 0;

        SemVer() = default;
        SemVer(int maj, int min, int pat) : major(maj), minor(min), patch(pat) {}

        static SemVer parse(const std::string& str);

        std::string toString() const;

        bool operator==(const SemVer& other) const;
        bool operator!=(const SemVer& other) const;
        bool operator<(const SemVer& other) const;
        bool operator<=(const SemVer& other) const;
        bool operator>(const SemVer& other) const;
        bool operator>=(const SemVer& other) const;
    };
}
