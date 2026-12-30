#include "ReflectionLibraryErrors.hpp"

#include <system_error>
#include <unordered_map>

namespace util
{
    namespace fs = std::filesystem;

    namespace
    {
        constexpr const char* IMPORT_HINT = "getClass() returns a Class: import lib/reflect/Class.mt to use it ";

        std::string generic(const std::string& path)
        {
            return fs::path(path).generic_string();
        }

        // exceptions/Exception.mt of one library against the same file of another.
        bool isSameLibraryFile(const std::string& a, const std::string& b)
        {
            const fs::path left(a);
            const fs::path right(b);
            return left.filename() == right.filename()
                && left.parent_path().filename() == right.parent_path().filename();
        }

        // `target` as written from `directory`; whole when on another drive.
        std::string spelledFrom(const fs::path& directory, const fs::path& target)
        {
            std::error_code ec;
            const fs::path relative = fs::relative(target, directory, ec);
            return (ec || relative.empty() ? target : relative).generic_string();
        }

        // The library folder of a Class.mt, in either layout.
        fs::path libraryFolderOf(const fs::path& classFile)
        {
            const fs::path folder = classFile.parent_path().parent_path();
            return folder.filename() == "core" ? folder.parent_path() : folder;
        }

        std::string searchedPlaces(const StandardLibraryLocations& locations)
        {
            return "the files the program imports, the project's search paths and aliases, "
                + std::string(StandardLibraryLocations::ENVIRONMENT_VARIABLE)
                + (locations.environment ? " (" + generic(*locations.environment) + ")" : " (not set)")
                + (locations.besideExecutable ? ", " + generic(*locations.besideExecutable) : "");
        }
    }

    std::string LibraryNameClash::message(const std::string& callSite) const
    {
        if (twoLibraries)
        {
            return "two standard libraries in one program: '" + program.name + "' is declared in "
                + generic(program.file) + " and in " + generic(library.file)
                + "; import everything from one of them";
        }
        return std::string(program.isInterface ? "interface" : "class") + " '" + program.name
            + "' has the name of a class of the reflection library (" + generic(library.file)
            + ") that getClass() at " + generic(callSite) + " brings in: rename it";
    }

    std::optional<LibraryNameClash> findLibraryClash(const std::vector<DeclaredType>& program,
                                                     const std::vector<DeclaredType>& library)
    {
        std::unordered_map<std::string, const DeclaredType*> byName;
        for (const auto& type : library) byName.emplace(type.name, &type);

        std::optional<LibraryNameClash> first;
        for (const auto& type : program)
        {
            const auto it = byName.find(type.name);
            if (it == byName.end()) continue;
            LibraryNameClash clash{type, *it->second, isSameLibraryFile(type.file, it->second->file)};
            if (clash.twoLibraries) return clash;
            if (!first) first = std::move(clash);
        }
        return first;
    }

    MissingReflectionLibrary missingReflectionLibrary(const StandardLibrarySearch& search,
                                                      const std::string& callFile)
    {
        const auto nearby = StandardLibrarySearch::classFileNear(callFile);
        if (!nearby)
        {
            return {IMPORT_HINT + std::string("(no standard library found; looked in ")
                        + searchedPlaces(search.locations) + "). Set "
                        + StandardLibraryLocations::ENVIRONMENT_VARIABLE
                        + " to the folder that holds reflect/Class.mt or core/reflect/Class.mt",
                    ""};
        }
        if (!search.mayImport(*nearby))
        {
            return {IMPORT_HINT + std::string("(add <SearchPath>")
                        + spelledFrom(search.projectRoot, libraryFolderOf(*nearby))
                        + "</SearchPath> to the project's <Imports>)",
                    ""};
        }
        std::error_code ec;
        const fs::path directory = fs::absolute(callFile, ec).parent_path();
        return {IMPORT_HINT + std::string("(import * from \"") + spelledFrom(directory, *nearby) + "\";)",
                *nearby};
    }

    MissingReflectionLibrary missingProxyLibrary(const StandardLibrarySearch& search, const std::string& file)
    {
        // Only a library an import may name: not one beside the executable.
        StandardLibrarySearch importable = search;
        importable.locations = {};
        std::optional<std::string> classFile;
        if (const auto roots = importable.roots(); !roots.empty()) classFile = roots.front().classFile;
        else if (auto nearby = StandardLibrarySearch::classFileNear(file); nearby && search.mayImport(*nearby)) classFile = nearby;

        const std::string message = "@Proxyable needs class Proxy: import lib/reflect/Proxy.mt to use it";
        std::error_code ec;
        const fs::path proxyFile = classFile ? fs::path(*classFile).parent_path() / "Proxy.mt" : fs::path();
        if (!classFile || !fs::is_regular_file(proxyFile, ec)) return {message, ""};
        const fs::path directory = fs::absolute(file, ec).parent_path();
        return {message + " (import * from \"" + spelledFrom(directory, proxyFile) + "\";)", proxyFile.string()};
    }
}
