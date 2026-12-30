#include "LibraryLinker.hpp"
#include "MtcLibSerializer.hpp"
#include <stdexcept>

namespace project::mtclib
{
    LibraryLinker::LibraryLinker(const std::string& projectRoot)
        : pathResolver(projectRoot)
    {
    }

    void LibraryLinker::addSearchPath(const std::string& path)
    {
        pathResolver.addSearchPath(path);
    }

    void LibraryLinker::setLockfileVersions(
        const std::unordered_map<std::string, std::string>& versions)
    {
        lockedVersions = versions;
    }

    std::vector<MtcLibProgram> LibraryLinker::linkDependencies(const ProjectConfig& config)
    {
        loadedLibraries.clear();

        // Load each declared dependency and its transitive dependencies.
        // Lockfile-pinned versions override the declared range so the resolver
        // points at the exact build the user has on disk.
        for (const auto& dep : config.dependencies.packages) {
            auto lockedIt = lockedVersions.find(dep.name);
            const std::string& version = (lockedIt != lockedVersions.end())
                ? lockedIt->second
                : dep.versionRange;
            loadLibraryRecursive(dep.name, version);
        }

        if (loadedLibraries.empty()) {
            return {};
        }

        // Resolve dependency ordering
        auto resolution = dependencyResolver.resolve(loadedLibraries);
        if (!resolution.success) {
            throw std::runtime_error("Library dependency resolution failed: " + resolution.errorMessage);
        }

        // Return libraries in topological load order
        std::vector<MtcLibProgram> result;
        for (const auto& name : resolution.loadOrder) {
            auto it = loadedLibraries.find(name);
            if (it != loadedLibraries.end()) {
                result.push_back(std::move(it->second));
            }
        }

        return result;
    }

    void LibraryLinker::loadLibraryRecursive(
        const std::string& libraryName, const std::string& versionConstraint)
    {
        // Skip if already loaded (deduplication)
        if (loadedLibraries.count(libraryName)) {
            return;
        }

        // Resolve path. Lockfile pinning is applied at the top-level call site
        // in linkDependencies; transitive deps still flow through the declared
        // versionConstraint as encoded in the .mtcLib metadata.
        auto lockedIt = lockedVersions.find(libraryName);
        std::string effectiveVersion = (lockedIt != lockedVersions.end())
            ? lockedIt->second
            : versionConstraint;

        // Store before resolving transitive deps (prevents cycles)
        loadedLibraries[libraryName] = findLibrary(libraryName, effectiveVersion);

        // Recursively load transitive dependencies
        for (const auto& dep : loadedLibraries[libraryName].dependencies) {
            loadLibraryRecursive(dep.name, dep.versionConstraint);
        }
    }

    MtcLibProgram LibraryLinker::findLibrary(const std::string& libraryName, const std::string& version) const
    {
        // MYT-757: the name of a flat file says nothing about its version.
        std::string others;
        for (const auto& path : pathResolver.filesFor(libraryName, version)) {
            std::string problem;
            try {
                MtcLibProgram library = MtcLibSerializer::readFile(path);
                const auto& found = library.metadata;
                if (found.name == libraryName && DependencyResolver::satisfies(found.version, version)) return library;
                problem = "Library file " + path + " has '" + found.name + "' " + found.version;
            }
            catch (const std::exception& e) {
                problem = e.what();  // damaged: another file may have it
            }
            others += (others.empty() ? "" : "\n") + problem;
        }
        if (!others.empty()) throw std::runtime_error(others + "; needed is '" + libraryName + "' " + version);
        throwLibraryNotFound(libraryName, version);
    }

    void LibraryLinker::throwLibraryNotFound(const std::string& libraryName, const std::string& version) const
    {
        // ProjectBuilder partitions <Package> deps and only routes ones WITHOUT
        // mt_modules source through here, so reaching this error means the dep
        // is genuinely missing — neither source nor bytecode is on disk.
        throw std::runtime_error(
            "Library '" + libraryName + "' not found" +
            (version.empty() ? "" : " in a version that '" + version + "' asks for") + ".\n"
            "  Declared as a <Package> dependency but no source (mt_modules/@" +
            libraryName + "/) or compiled .mtcLib is on disk.\n"
            "  Run `mtpm install` to fetch the package from its <Source>, or\n"
            "  place a pre-built " + libraryName + ".mtcLib on a search path.\n"
            "  Searched: " + pathResolver.describePlaces(libraryName));
    }
}
