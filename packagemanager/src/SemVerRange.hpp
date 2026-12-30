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
            "'>=1.2.3 <2.0.0' for both, '^1.2.3 || ^2.0.0' for either, 1.2.3-beta for this one alone, "
            "and * or latest for any";

        // Throws std::runtime_error when the text has none of these forms. One
        // that has no sign of a range is the whole text of one version: a
        // library may have any, such as 2024a.
        static SemVerRange parse(const std::string& text);

        // A version with a suffix, such as 1.2.3-beta, is in no range of
        // numbers: only its own text and the range of any version take it.
        bool satisfiedBy(const SemVer& version) const;

        // Whether it is the text of one version that is no version number.
        bool isText() const { return alternatives.empty(); }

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

    // Find the highest version in a list that satisfies the range; one with a
    // suffix only when there is no other
    SemVer findBestMatch(const std::vector<SemVer>& versions, const SemVerRange& range);
}
