#pragma once
#include "SemVer.hpp"
#include <string>
#include <vector>

namespace packagemanager
{
    // The versions that a <Package Version="..."> asks for, for mType and mtpm.
    class SemVerRange
    {
    public:
        // The forms that parse() takes, for messages.
        static constexpr const char* FORMS =
            "1.2.3, =1.2.3, 1.2, 1.x, ^1.2.3, ~1.2.3, >=1.2.3, >1.2.3, <=1.2.3, <1.2.3, "
            "'>=1.2.3 <2.0.0' for both, '^1.2.3 || ^2.0.0' for either, and * or latest for any";

        // Throws std::runtime_error when the text has none of these forms.
        static SemVerRange parse(const std::string& text);

        bool satisfiedBy(const SemVer& version) const;

        // Any version will do, also one that is no version number.
        bool isAny() const;

        // As it was written.
        const std::string& toString() const { return text; }

    private:
        // From `first` up to `end`, which is not in it.
        struct Span
        {
            SemVer first;
            SemVer end;
        };

        static Span everyVersion();
        static Span startingWith(const std::string& version);
        static Span comparedBy(const std::string& comparison, const std::string& version);
        static Span allOf(const std::string& comparisons);

        std::string text;
        std::vector<Span> alternatives;
    };

    // Find the highest version in a list that satisfies the range
    SemVer findBestMatch(const std::vector<SemVer>& versions, const SemVerRange& range);
}
