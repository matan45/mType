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
        std::string prerelease;  // "beta.1" of 1.2.3-beta.1, else empty

        SemVer() = default;
        SemVer(int maj, int min, int pat) : major(maj), minor(min), patch(pat) {}

        static SemVer parse(const std::string& str);

        // Below 0, 0 or above 0, as for the version numbers: beta.2 comes
        // before beta.10 and beta.x, and all of them before the version
        // itself, whose suffix is empty.
        static int comparePrereleases(const std::string& a, const std::string& b);

        std::string toString() const;

        bool operator==(const SemVer& other) const;
        bool operator!=(const SemVer& other) const;
        bool operator<(const SemVer& other) const;
        bool operator<=(const SemVer& other) const;
        bool operator>(const SemVer& other) const;
        bool operator>=(const SemVer& other) const;
    };
}
