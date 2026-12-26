#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "ProjectConfig.hpp"
#include "mtclib/MtcLibFormat.hpp"
#include "../diagnostics/Diagnostic.hpp"
#include "../services/ImportManager.hpp"
#include "../vm/bytecode/LibraryReference.hpp"

namespace environment
{
    class Environment;
}

namespace project
{
    /**
     * The packages of a project that are compiled libraries (.mtcLib), for
     * whatever compiles one of its files: a build, --compile, a direct run.
     *
     * mType has two models for a <Package>:
     *   (a) Source, from `mtpm install`: mt_modules/@<name>/ has it, an alias
     *       names it, and the compiler takes it in as any import.
     *   (b) Compiled: <name>.mtcLib is on a search path. Only these are found
     *       here.
     */
    class PackageLinker
    {
    public:
        // The compiled packages with their own dependencies, dependencies
        // first. Throws when one is missing or has another version.
        static std::vector<mtclib::MtcLibProgram> find(const ProjectConfig& config);

        // Why a package cannot be used, by its name.
        using Problems = std::map<std::string, std::string>;

        // For a script, which need not import every package: those that are
        // there. `problems` gets the others.
        static std::vector<mtclib::MtcLibProgram> findUsable(const ProjectConfig& config, Problems& problems);

        // Makes their types and functions known to a compiler, and adds a
        // warning for each two that hold a class in different versions, or of
        // which one was compiled with another build of the other.
        static void registerSymbols(const std::vector<mtclib::MtcLibProgram>& libraries,
                                    const std::shared_ptr<environment::Environment>& environment,
                                    std::vector<diagnostics::Diagnostic>& warnings);

        // What the compiled program says of them.
        static std::vector<vm::bytecode::LibraryReference> references(
            const std::vector<mtclib::MtcLibProgram>& libraries);

        // What an `import lib` in the project may name: a package that has none
        // of the problems.
        static services::LibraryImports imports(const ProjectConfig& config, const Problems& problems = {});

        // The project's search paths, absolute.
        static std::vector<std::string> searchPaths(const ProjectConfig& config);
    };
}
