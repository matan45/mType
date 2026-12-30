#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include <optional>
#include <utility>

namespace project::mtclib
{
    /**
     * Resolves library names to .mtcLib file paths.
     * Search order: the registry when a version is asked for, then the project
     * libs dir, user libs dir, MTCPATH env var paths and the added paths.
     * MYT-757: never the current folder, unless it is given.
     */
    class MtcPathResolver
    {
    public:
        // The places where libraries are installed, for every program.
        MtcPathResolver();
        // First the libs folder of a project.
        explicit MtcPathResolver(const std::string& projectRoot);

        // Add a flat search path: <dir>/<name>.mtcLib or <dir>/<name>-<version>.mtcLib
        void addSearchPath(const std::string& path);
        void addFirstSearchPaths(const std::vector<std::string>& paths);

        // Add a registry-style root: <root>/<name>/<version>/<name>.mtcLib
        void addRegistryRoot(const std::string& path);

        // Resolve a library name to its .mtcLib file path: the first of filesFor()
        std::optional<std::string> resolve(const std::string& libraryName, const std::string& constraint = "") const;

        // Every file that may be the library in a version that `constraint`
        // (<Package Version="...">) asks for, the best first: those of the
        // registry, the highest version first, then the search paths in their
        // order. The name <name>.mtcLib does not tell the version: read the
        // file.
        std::vector<std::string> filesFor(const std::string& libraryName, const std::string& constraint) const;

        // Every file that may be this version of the library, in the order of
        // the search. A flat file can hold another version: read it.
        std::vector<std::string> candidates(const std::string& libraryName, const std::string& version) const;

        // Every place it looks in for the library, for an error message.
        std::string describePlaces(const std::string& libraryName) const;

    private:
        // The version a file's name or folder tells, and the file.
        using Versions = std::vector<std::pair<std::string, std::filesystem::path>>;

        std::vector<std::string> searchPaths;
        std::vector<std::string> registryRoots;

        void addInstalledLibraries();
        void loadMtcPathEnv();

        std::vector<std::filesystem::path> inRegistry(
            const std::string& libraryName, const std::string& constraint) const;
        // Of <dir>/<name>.mtcLib: the files <dir>/<name>-<version>.mtcLib.
        static std::vector<std::filesystem::path> versionedFiles(
            const std::filesystem::path& file, const std::string& constraint);
        static std::vector<std::filesystem::path> highestFirst(Versions versions);

        // Numeric dotted-component compare for version directory names so
        // "1.10.0" sorts above "1.9.0". Returns below, equal to or above 0,
        // like strcmp. Trailing suffixes compare as in SemVer, any other
        // non-numeric tail by its text.
        static int compareDottedVersions(const std::string& a, const std::string& b);
    };
}
