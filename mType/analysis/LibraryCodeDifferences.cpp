#include "LibraryCodeDifferences.hpp"
#include <algorithm>
#include <cstddef>
#include <utility>
#include "../diagnostics/DiagnosticBuilder.hpp"
#include "../diagnostics/ErrorCodeRegistry.hpp"
#include "../environment/Environment.hpp"
#include "../environment/registry/TypeDeclarationClash.hpp"

namespace analysis
{
    namespace
    {
        constexpr size_t MAX_NAMES = 10;

        // Keys of the warning's data.
        constexpr const char* REGISTERED_BY = "library";
        constexpr const char* DECLARED_BY = "otherLibrary";
        constexpr const char* CLASS_NAME = "class";
        constexpr const char* FILE_NAME = "file";

        // "A, B and C"; the first ones and how many are left out of many.
        std::string listed(const std::vector<std::string>& names)
        {
            const size_t shown = std::min(names.size(), MAX_NAMES);
            std::string text;
            for (size_t i = 0; i < shown; ++i)
            {
                const bool last = i + 1 == names.size() && i > 0;
                text += (i == 0 ? "" : last ? " and " : ", ") + names[i];
            }
            return shown == names.size() ? text : text + " and " + std::to_string(names.size() - shown) + " more";
        }

        void addName(std::vector<std::string>& names, const std::string& name)
        {
            if (std::find(names.begin(), names.end(), name) == names.end()) names.push_back(name);
        }

        std::string fileName(const std::string& path)
        {
            return path.substr(path.rfind('/') + 1);
        }
    }

    void LibraryCodeDifferences::compare(const environment::Environment& environment, const std::string& name,
                                         const Origin& candidate, const errors::SourceLocation& place)
    {
        const auto registered = environment::registry::TypeDeclarationClash::otherCode(environment, name, candidate);
        if (!registered) return;
        const std::string& file = candidate.sourceFile.empty() ? registered->sourceFile : candidate.sourceFile;
        add({registered->library, candidate.library, place, {name}, {fileName(file)}});
    }

    void LibraryCodeDifferences::add(const Difference& difference)
    {
        const auto known = std::find_if(differences.begin(), differences.end(), [&](const Difference& other) {
            return other.registeredBy == difference.registeredBy && other.declaredBy == difference.declaredBy;
        });
        if (known == differences.end())
        {
            differences.push_back(difference);
            return;
        }
        for (const auto& name : difference.classes) addName(known->classes, name);
        for (const auto& name : difference.files) addName(known->files, name);
    }

    std::vector<diagnostics::Diagnostic> LibraryCodeDifferences::takeWarnings()
    {
        std::vector<diagnostics::Diagnostic> warnings;
        for (const auto& difference : differences) warnings.push_back(warningFor(difference));
        differences.clear();
        return warnings;
    }

    void LibraryCodeDifferences::joinWarnings(std::vector<diagnostics::Diagnostic>& warnings)
    {
        LibraryCodeDifferences all;
        std::vector<diagnostics::Diagnostic> others;
        for (auto& warning : warnings)
        {
            if (warning.code == &diagnostics::codes::OtherLibraryCode) all.add(differenceOf(warning));
            else others.push_back(std::move(warning));
        }
        warnings = std::move(others);
        for (auto& warning : all.takeWarnings()) warnings.push_back(std::move(warning));
    }

    LibraryCodeDifferences::Difference LibraryCodeDifferences::differenceOf(const diagnostics::Diagnostic& warning)
    {
        Difference difference;
        difference.place = warning.primarySpan.start;
        for (const auto& [key, value] : warning.extraData)
        {
            if (key == REGISTERED_BY) difference.registeredBy = value;
            else if (key == DECLARED_BY) difference.declaredBy = value;
            else if (key == CLASS_NAME) difference.classes.push_back(value);
            else if (key == FILE_NAME) difference.files.push_back(value);
        }
        return difference;
    }

    diagnostics::Diagnostic LibraryCodeDifferences::warningFor(const Difference& difference)
    {
        const bool ofProgram = difference.declaredBy.empty();
        const std::string count = std::to_string(difference.classes.size()) +
                                  (difference.classes.size() == 1 ? " class" : " classes");
        const std::string first = "'" + difference.registeredBy + "'";

        diagnostics::Suggestion help;
        help.label = "build both with the same " + listed(difference.files);

        diagnostics::DiagnosticBuilder builder(diagnostics::codes::OtherLibraryCode);
        if (ofProgram)
        {
            builder.withMessage("library " + first + " was built with another version of " + count +
                                " of this program: " + listed(difference.classes))
                   .withPrimary(difference.place, "the program's version")
                   .withNote("a method runs the version of the code that calls it; a static field starts with the "
                             "library's value");
        }
        else
        {
            builder.withMessage("libraries " + first + " and '" + difference.declaredBy +
                                "' were built with different versions of " + count + ": " + listed(difference.classes))
                   .withNote("a method runs the version of the library that calls it; a static field starts with the "
                             "value of " + first);
        }
        builder.withData(REGISTERED_BY, difference.registeredBy).withData(DECLARED_BY, difference.declaredBy);
        for (const auto& name : difference.classes) builder.withData(CLASS_NAME, name);
        for (const auto& name : difference.files) builder.withData(FILE_NAME, name);
        return builder.withSuggestion(std::move(help)).build();
    }
}
