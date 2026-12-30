#include "SemVerRange.hpp"
#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>

namespace packagemanager
{
    namespace
    {
        constexpr int LAST = std::numeric_limits<int>::max();
        constexpr size_t PARTS = 3;  // of a version

        std::runtime_error invalid(const std::string& text)
        {
            return std::runtime_error("Invalid version range '" + text + "': accepted are " + SemVerRange::FORMS);
        }

        int numberOf(const std::string& digits)
        {
            constexpr size_t MAX_DIGITS = 9;  // below LAST: the version after any of them exists
            if (digits.empty() || digits.size() > MAX_DIGITS ||
                digits.find_first_not_of("0123456789") != std::string::npos)
            {
                throw invalid(digits);
            }
            return std::stoi(digits);
        }

        bool isTextOfVersion(const std::string& text)
        {
            return !text.empty() && text.front() != ' ' && text.back() != ' ' &&
                   text.find_first_of("^~<>=*|") == std::string::npos;
        }

        bool isWildcard(const std::string& part)
        {
            return part == "x" || part == "X" || part == "*";
        }

        // The numbers of "1.2.3", "1.2" and "1.x".
        std::vector<int> numbersOf(const std::string& version)
        {
            std::vector<int> numbers;
            bool isOpen = false;
            size_t parts = 0;
            for (size_t start = 0; start <= version.size(); ++parts)
            {
                const size_t end = std::min(version.find('.', start), version.size());
                const std::string part = version.substr(start, end - start);
                if (parts == PARTS || (isOpen && !isWildcard(part))) throw invalid(version);
                isOpen = isWildcard(part);
                if (!isOpen) numbers.push_back(numberOf(part));
                start = end + 1;
            }
            return numbers;
        }

        SemVer firstOf(std::vector<int> numbers)
        {
            numbers.resize(PARTS);
            return {numbers[0], numbers[1], numbers[2]};
        }

        // The first version that does not start with the numbers any more.
        SemVer endOf(std::vector<int> numbers)
        {
            if (numbers.empty()) return {LAST, LAST, LAST};
            ++numbers.back();
            return firstOf(std::move(numbers));
        }
    }

    SemVerRange::Span SemVerRange::everyVersion()
    {
        return {{0, 0, 0}, {LAST, LAST, LAST}};
    }

    SemVerRange::Span SemVerRange::startingWith(const std::string& version)
    {
        const auto numbers = numbersOf(version);
        return {firstOf(numbers), endOf(numbers)};
    }

    SemVerRange::Span SemVerRange::comparedBy(const std::string& comparison, const std::string& version)
    {
        if (comparison.empty() && version == "latest") return everyVersion();

        const Span asked = startingWith(version);
        if (comparison.empty() || comparison == "=") return asked;
        if (comparison == ">=") return {asked.first, everyVersion().end};
        if (comparison == ">") return {asked.end, everyVersion().end};
        if (comparison == "<=") return {everyVersion().first, asked.end};
        if (comparison == "<") return {everyVersion().first, asked.first};

        // ^1.2.3: the same major version. ~1.2.3: the same minor one too.
        auto numbers = numbersOf(version);
        const size_t kept = comparison == "^" ? 1 : comparison == "~" ? 2 : 0;
        if (kept == 0) throw invalid(comparison + version);
        numbers.resize(std::min(numbers.size(), kept));
        return {asked.first, endOf(numbers)};
    }

    SemVerRange::Span SemVerRange::allOf(const std::string& comparisons)
    {
        const std::string between = " ,";
        const std::string symbols = "<>=^~";
        Span all = everyVersion();
        size_t at = comparisons.find_first_not_of(between);
        if (at == std::string::npos) throw invalid(comparisons);
        while (at != std::string::npos)
        {
            const size_t version = comparisons.find_first_not_of(symbols, at);
            const size_t start = std::min(comparisons.find_first_not_of(' ', version), comparisons.size());
            const size_t end = std::min(comparisons.find_first_of(between + symbols, start), comparisons.size());
            const Span next = comparedBy(comparisons.substr(at, version - at), comparisons.substr(start, end - start));
            all = {std::max(all.first, next.first), std::min(all.end, next.end)};
            at = comparisons.find_first_not_of(between, end);
        }
        return all;
    }

    SemVerRange SemVerRange::parse(const std::string& text)
    {
        const std::string either = "||";
        SemVerRange range;
        range.text = text;
        try
        {
            for (size_t start = 0; start != std::string::npos;)
            {
                const size_t end = text.find(either, start);
                range.alternatives.push_back(allOf(text.substr(start, end - start)));
                start = end == std::string::npos ? end : end + either.size();
            }
        }
        catch (const std::exception&)
        {
            if (!isTextOfVersion(text)) throw invalid(text);  // as a whole, not the part that is wrong
            range.alternatives.clear();
        }
        return range;
    }

    bool SemVerRange::satisfiedBy(const SemVer& version) const
    {
        if (isText()) return version.toString() == text;
        if (!version.prerelease.empty()) return isAny();
        return std::any_of(alternatives.begin(), alternatives.end(), [&version](const Span& span) {
            return version >= span.first && version < span.end;
        });
    }

    bool SemVerRange::isAny() const
    {
        const Span every = everyVersion();
        return std::any_of(alternatives.begin(), alternatives.end(), [&every](const Span& span) {
            return span.first == every.first && span.end == every.end;
        });
    }

    SemVer findBestMatch(const std::vector<SemVer>& versions, const SemVerRange& range)
    {
        const auto isBetter = [](const SemVer& version, const SemVer& than) {
            if (version.prerelease.empty() != than.prerelease.empty()) return version.prerelease.empty();
            return version > than;
        };
        const SemVer* best = nullptr;
        for (const auto& version : versions)
        {
            if (range.satisfiedBy(version) && (!best || isBetter(version, *best))) best = &version;
        }
        if (!best) throw std::runtime_error("No version satisfies range: " + range.toString());
        return *best;
    }
}
