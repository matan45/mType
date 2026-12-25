#pragma once
#include <string>
#include <vector>
#include <optional>
#include <unordered_map>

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

        // Resolve a library name to its .mtcLib file path
        std::optional<std::string> resolve(const std::string& libraryName) const;

        // Resolve with version constraint
        std::optional<std::string> resolve(const std::string& libraryName, const std::string& version) const;

        // Every file that may be this version of the library, in the order of
        // the search. A flat file can hold another version: read it.
        std::vector<std::string> candidates(const std::string& libraryName, const std::string& version) const;

        // Every place it looks in, for an error message.
        std::string describePlaces() const;

        // Get all configured flat search paths
        const std::vector<std::string>& getSearchPaths() const { return searchPaths; }

        // Get all configured registry roots
        const std::vector<std::string>& getRegistryRoots() const { return registryRoots; }

    private:
        std::vector<std::string> searchPaths;
        std::vector<std::string> registryRoots;
        mutable std::unordered_map<std::string, std::string> cache;

        void addInstalledLibraries();
        void loadMtcPathEnv();

        std::optional<std::string> resolveInRegistry(
            const std::string& libraryName, const std::string& version) const;
        std::optional<std::string> resolveInRegistryHighest(
            const std::string& libraryName) const;

        // Numeric dotted-component compare for version directory names so
        // "1.10.0" sorts above "1.9.0". Returns -1/0/+1 like strcmp.
        // Falls back to lex compare on any trailing non-numeric tail.
        static int compareDottedVersions(const std::string& a, const std::string& b);
    };
}
