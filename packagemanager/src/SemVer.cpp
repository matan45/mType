#include "SemVer.hpp"
#include <algorithm>
#include <cstddef>
#include <vector>

namespace packagemanager
{
    namespace
    {
        const std::string DIGITS = "0123456789";

        bool isNumber(const std::string& text)
        {
            return !text.empty() && text.find_first_not_of(DIGITS) == std::string::npos;
        }

        std::vector<std::string> partsOf(const std::string& text)
        {
            std::vector<std::string> parts;
            for (size_t start = 0; start <= text.size();)
            {
                const size_t end = std::min(text.find('.', start), text.size());
                parts.push_back(text.substr(start, end - start));
                start = end + 1;
            }
            return parts;
        }

        bool isPrerelease(const std::string& text)
        {
            const std::string letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-";
            const auto parts = partsOf(text);
            return std::all_of(parts.begin(), parts.end(), [&letters](const std::string& part) {
                return !part.empty() && part.find_first_not_of(DIGITS + letters) == std::string::npos;
            });
        }

        // Numbers come before words, and compare as such, whatever their length.
        int compareParts(const std::string& a, const std::string& b)
        {
            if (isNumber(a) != isNumber(b)) return isNumber(a) ? -1 : 1;
            if (!isNumber(a)) return a.compare(b);
            const std::string first = a.substr(std::min(a.find_first_not_of('0'), a.size()));
            const std::string second = b.substr(std::min(b.find_first_not_of('0'), b.size()));
            if (first.size() != second.size()) return first.size() < second.size() ? -1 : 1;
            return first.compare(second);
        }
    }

    SemVer SemVer::parse(const std::string& str)
    {
        constexpr size_t MAX_DIGITS = 9;  // fits an int
        const size_t dash = std::min(str.find('-'), str.size());
        const auto numbers = partsOf(str.substr(0, dash));
        const bool areNumbers = numbers.size() == 3 && std::all_of(numbers.begin(), numbers.end(), [](const auto& number) {
            return isNumber(number) && number.size() <= MAX_DIGITS;
        });
        const std::string suffix = str.substr(std::min(dash + 1, str.size()));
        if (!areNumbers || (dash < str.size() && !isPrerelease(suffix)))
        {
            throw std::runtime_error("Invalid semver (three numbers, at most with a suffix as in 1.2.3-beta.1): " + str);
        }
        SemVer version(std::stoi(numbers[0]), std::stoi(numbers[1]), std::stoi(numbers[2]));
        version.prerelease = suffix;
        return version;
    }

    int SemVer::comparePrereleases(const std::string& a, const std::string& b)
    {
        if (a.empty() || b.empty()) return a.empty() - b.empty();
        const auto first = partsOf(a);
        const auto second = partsOf(b);
        for (size_t i = 0; i < std::min(first.size(), second.size()); ++i)
        {
            if (const int order = compareParts(first[i], second[i]); order != 0) return order;
        }
        return static_cast<int>(first.size()) - static_cast<int>(second.size());
    }

    std::string SemVer::toString() const
    {
        return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch) +
               (prerelease.empty() ? "" : "-" + prerelease);
    }

    bool SemVer::operator==(const SemVer& other) const
    {
        return major == other.major && minor == other.minor && patch == other.patch && prerelease == other.prerelease;
    }

    bool SemVer::operator!=(const SemVer& other) const
    {
        return !(*this == other);
    }

    bool SemVer::operator<(const SemVer& other) const
    {
        if (major != other.major) return major < other.major;
        if (minor != other.minor) return minor < other.minor;
        if (patch != other.patch) return patch < other.patch;
        return comparePrereleases(prerelease, other.prerelease) < 0;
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
