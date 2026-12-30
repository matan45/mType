#include "MtcPathResolver.hpp"
#include "DependencyResolver.hpp"
#include "../ProjectNames.hpp"
#include "SemVer.hpp"
#include <filesystem>
#include <cstdlib>
#include <sstream>
#include <algorithm>
#include <system_error>
#include <utility>
#include <vector>

namespace project::mtclib
{
    MtcPathResolver::MtcPathResolver()
    {
        addInstalledLibraries();
        loadMtcPathEnv();
    }

    MtcPathResolver::MtcPathResolver(const std::string& projectRoot) : MtcPathResolver()
    {
        addFirstSearchPaths({(std::filesystem::path(projectRoot) / "libs").string()});
    }

    void MtcPathResolver::addInstalledLibraries()
    {
        // User-level libs directory
#ifdef _WIN32
        const char* home = std::getenv("USERPROFILE");
#else
        const char* home = std::getenv("HOME");
#endif
        if (home) {
            auto userLibs = std::filesystem::path(home) / ".mtype" / "libs";
            searchPaths.push_back(userLibs.string());

            // mtpm package registry (populated by `mtpm install`).
            // Layout: <root>/<name>/<version>/<name>.mtcLib
            auto userRegistry = std::filesystem::path(home) / ".mtype" / "registry";
            registryRoots.push_back(userRegistry.string());
        }
    }

    void MtcPathResolver::loadMtcPathEnv()
    {
        const char* mtcPath = std::getenv("MTCPATH");
        if (!mtcPath) return;

        std::string pathStr(mtcPath);
        std::istringstream stream(pathStr);
        std::string segment;

#ifdef _WIN32
        char delimiter = ';';
#else
        char delimiter = ':';
#endif

        while (std::getline(stream, segment, delimiter)) {
            if (!segment.empty()) {
                searchPaths.push_back(segment);
            }
        }
    }

    void MtcPathResolver::addSearchPath(const std::string& path)
    {
        searchPaths.push_back(path);
    }

    void MtcPathResolver::addRegistryRoot(const std::string& path)
    {
        registryRoots.push_back(path);
    }

    void MtcPathResolver::addFirstSearchPaths(const std::vector<std::string>& paths)
    {
        searchPaths.insert(searchPaths.begin(), paths.begin(), paths.end());
    }

    std::vector<std::string> MtcPathResolver::candidates(
        const std::string& libraryName, const std::string& version) const
    {
        namespace fs = std::filesystem;
        std::vector<fs::path> places;
        for (const auto& folder : searchPaths) {
            places.push_back(fs::path(folder) / (libraryName + "-" + version + ".mtcLib"));
            places.push_back(fs::path(folder) / (libraryName + ".mtcLib"));
        }
        for (const auto& root : registryRoots) {
            places.push_back(fs::path(root) / libraryName / version / (libraryName + ".mtcLib"));
        }
        std::vector<std::string> found;
        for (const auto& place : places) {
            std::error_code ignored;
            if (fs::is_regular_file(place, ignored)) found.push_back(place.string());
        }
        return found;
    }

    std::string MtcPathResolver::describePlaces(const std::string& libraryName) const
    {
        std::string places;
        for (const auto& folder : searchPaths) places += (places.empty() ? "'" : ", '") + folder + "'";
        for (const auto& root : registryRoots) {
            places += (places.empty() ? "'" : ", '") + root + "/" + libraryName + "/<version>'";
        }
        return places;
    }

    std::optional<std::string> MtcPathResolver::resolve(
        const std::string& libraryName, const std::string& constraint) const
    {
        const auto files = filesFor(libraryName, constraint);
        return files.empty() ? std::nullopt : std::optional(files.front());
    }

    std::vector<std::string> MtcPathResolver::filesFor(
        const std::string& libraryName, const std::string& constraint) const
    {
        namespace fs = std::filesystem;
        // The name may come from the file of another library.
        if (!ProjectNames::problemWithName(libraryName).empty()) return {};

        // Only the names in the registry tell every version: it comes first
        // when one is asked for.
        std::vector<fs::path> files;
        if (!constraint.empty()) files = inRegistry(libraryName, constraint);
        for (const auto& folder : searchPaths) {
            const fs::path file = fs::path(folder) / (libraryName + ".mtcLib");
            const auto versioned = versionedFiles(file, constraint);
            std::error_code ignored;
            const bool exists = fs::is_regular_file(file, ignored);
            if (exists && constraint.empty()) files.push_back(file);
            files.insert(files.end(), versioned.begin(), versioned.end());
            if (exists && !constraint.empty()) files.push_back(file);
        }
        if (constraint.empty()) {
            const auto installed = inRegistry(libraryName, constraint);
            files.insert(files.end(), installed.begin(), installed.end());
        }

        std::vector<std::string> paths;
        for (const auto& file : files) paths.push_back(fs::canonical(file).string());
        return paths;
    }

    std::vector<std::filesystem::path> MtcPathResolver::inRegistry(
        const std::string& libraryName, const std::string& constraint) const
    {
        namespace fs = std::filesystem;
        Versions found;
        for (const auto& root : registryRoots) {
            std::error_code ignored;
            for (const auto& entry : fs::directory_iterator(fs::path(root) / libraryName, ignored)) {
                const std::string version = entry.path().filename().string();
                const fs::path file = entry.path() / (libraryName + ".mtcLib");
                if (!DependencyResolver::satisfies(version, constraint)) continue;
                if (fs::is_regular_file(file, ignored)) found.emplace_back(version, file);
            }
        }
        return highestFirst(std::move(found));
    }

    std::vector<std::filesystem::path> MtcPathResolver::versionedFiles(
        const std::filesystem::path& file, const std::string& constraint)
    {
        namespace fs = std::filesystem;
        const std::string start = file.stem().string() + "-";
        Versions found;
        std::error_code ignored;
        for (const auto& entry : fs::directory_iterator(file.parent_path(), ignored)) {
            const std::string name = entry.path().stem().string();
            if (entry.path().extension() != file.extension() || name.rfind(start, 0) != 0) continue;
            if (!entry.is_regular_file(ignored)) continue;
            const std::string version = name.substr(start.size());
            // "Cells-Extra-1.0.0" is another library, not a version of "Cells".
            const bool isVersion = version == constraint || (!version.empty() && version[0] >= '0' && version[0] <= '9');
            if (isVersion && DependencyResolver::satisfies(version, constraint)) found.emplace_back(version, entry.path());
        }
        return highestFirst(std::move(found));
    }

    std::vector<std::filesystem::path> MtcPathResolver::highestFirst(Versions versions)
    {
        // By number, so that 1.10.0 comes before 1.9.0. As for mtpm, a version
        // with a suffix is the choice only when there is no other.
        const auto hasSuffix = [](const std::string& version) { return version.find('-') != std::string::npos; };
        std::stable_sort(versions.begin(), versions.end(), [&hasSuffix](const auto& a, const auto& b) {
            if (hasSuffix(a.first) != hasSuffix(b.first)) return hasSuffix(b.first);
            return compareDottedVersions(a.first, b.first) > 0;
        });
        std::vector<std::filesystem::path> files;
        for (auto& [version, file] : versions) files.push_back(std::move(file));
        return files;
    }

    int MtcPathResolver::compareDottedVersions(const std::string& a, const std::string& b)
    {
        // Split each version into numeric components plus a trailing tail.
        // "1.10.0-rc.1" → components=[1, 10, 0], tail="-rc.1".
        auto parse = [](const std::string& s, std::vector<unsigned long long>& comps,
                        std::string& tail) {
            size_t i = 0;
            while (i < s.size()) {
                if (s[i] < '0' || s[i] > '9') break;
                unsigned long long n = 0;
                while (i < s.size() && s[i] >= '0' && s[i] <= '9') {
                    // Saturate on overflow rather than wrap — keeps ordering sane.
                    if (n > (~0ULL - 9) / 10) { n = ~0ULL; ++i; continue; }
                    n = n * 10 + static_cast<unsigned long long>(s[i] - '0');
                    ++i;
                }
                comps.push_back(n);
                if (i < s.size() && s[i] == '.') { ++i; continue; }
                break;
            }
            tail = s.substr(i);
        };

        std::vector<unsigned long long> compsA, compsB;
        std::string tailA, tailB;
        parse(a, compsA, tailA);
        parse(b, compsB, tailB);

        // Compare component by component; missing trailing components are 0.
        size_t n = std::max(compsA.size(), compsB.size());
        for (size_t i = 0; i < n; ++i) {
            unsigned long long va = i < compsA.size() ? compsA[i] : 0ULL;
            unsigned long long vb = i < compsB.size() ? compsB[i] : 0ULL;
            if (va < vb) return -1;
            if (va > vb) return  1;
        }

        // Numeric prefix equal: a tail such as -rc.1 has numbers too.
        if (!tailA.empty() && !tailB.empty() && tailA[0] == '-' && tailB[0] == '-') {
            return packagemanager::SemVer::comparePrereleases(tailA.substr(1), tailB.substr(1));
        }
        if (tailA < tailB) return -1;
        if (tailA > tailB) return  1;
        return 0;
    }
}
