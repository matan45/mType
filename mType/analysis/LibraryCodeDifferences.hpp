#pragma once

#include <string>
#include <vector>
#include "../diagnostics/Diagnostic.hpp"
#include "../environment/registry/DefinitionOrigin.hpp"
#include "../errors/SourceLocation.hpp"

namespace environment
{
    class Environment;
}

namespace analysis
{
    /**
     * MYT-737: the classes that a program and a library it uses, or two of its
     * libraries, both hold: declared alike, with other code. That is no error
     * (another declaration is, see TypeDeclarationClash), as a library brings
     * the standard library classes it was built with. But the program then runs
     * a mix of both versions, so the build says so: MT-W2003.
     */
    class LibraryCodeDifferences
    {
    public:
        using Origin = runtimeTypes::klass::DefinitionOrigin;

        // Compares `candidate`'s class `name` with the registered one. `place`
        // is where the program declares it, for a class of the program.
        void compare(const environment::Environment& environment, const std::string& name, const Origin& candidate,
                     const errors::SourceLocation& place = errors::SourceLocation());

        // One warning for each library whose classes differ. Forgets them.
        std::vector<diagnostics::Diagnostic> takeWarnings();

        // For a build that compiles each source file by itself: the files use
        // different classes of one library, but it is one warning.
        static void joinWarnings(std::vector<diagnostics::Diagnostic>& warnings);

    private:
        struct Difference
        {
            std::string registeredBy;  // a library
            std::string declaredBy;    // another library; empty for the program
            errors::SourceLocation place;
            std::vector<std::string> classes;
            std::vector<std::string> files;
        };

        void add(const Difference& difference);
        static diagnostics::Diagnostic warningFor(const Difference& difference);
        static Difference differenceOf(const diagnostics::Diagnostic& warning);

        std::vector<Difference> differences;
    };
}
