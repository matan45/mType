#include "ImportManager.hpp"
#include <algorithm>
#include <cstddef>
#include <map>
#include <filesystem>
#include "../ast/nodes/statements/ImportNode.hpp"
#include "../errors/FileException.hpp"
#include "ScriptFileKind.hpp"

namespace services
{
    namespace fs = std::filesystem;

    namespace
    {
        // Component-by-component prefix check. Using iterator comparison
        // defeats /projectroot-evil/file kinds of bypass that a string
        // find() would accept.
        bool isWithin(const fs::path& canonicalFile, const std::string& root)
        {
            fs::path canonicalRoot;
            try
            {
                canonicalRoot = fs::canonical(root);
            }
            catch (const std::filesystem::filesystem_error&)
            {
                canonicalRoot = fs::absolute(root).lexically_normal();
            }
            const auto [rootEnd, ignored] = std::mismatch(canonicalRoot.begin(), canonicalRoot.end(),
                                                          canonicalFile.begin(), canonicalFile.end());
            return rootEnd == canonicalRoot.end();
        }
    }

    void ImportManager::forgetResolvedPaths()
    {
        resolvedPathMemo.clear();
        consistentPathMemo.clear();
    }

    void ImportManager::setBaseDirectory(const std::string& dir)
    {
        baseDirectory = dir;
        forgetResolvedPaths();
    }

    void ImportManager::setProjectRoot(const std::string& root)
    {
        forgetResolvedPaths();
        allowedRoots.clear();
        if (!root.empty())
        {
            allowedRoots.push_back(root);
        }
    }

    void ImportManager::addAllowedRoot(const std::string& root)
    {
        if (!root.empty())
        {
            allowedRoots.push_back(root);
            forgetResolvedPaths();
        }
    }

    void ImportManager::trustDirectory(const std::string& directory)
    {
        trustedDirectories.push_back(directory);
        forgetResolvedPaths();
    }

    std::string ImportManager::getProjectRoot() const
    {
        return allowedRoots.empty() ? std::string() : allowedRoots.front();
    }

    std::vector<std::string> ImportManager::searchDirectories() const
    {
        std::vector<std::string> directories;
        for (const auto& path : searchPaths)
        {
            directories.push_back((fs::path(baseDirectory) / path).string());
        }
        return directories;
    }

    std::vector<std::string> ImportManager::aliasDirectories() const
    {
        std::vector<std::string> directories;
        for (const auto& [name, target] : std::map<std::string, std::string>(pathAliases.begin(), pathAliases.end()))
        {
            directories.push_back((fs::path(baseDirectory) / target).string());
        }
        return directories;
    }

    void ImportManager::allowDeclaredDirectories()
    {
        for (const auto& directory : searchDirectories()) addAllowedRoot(directory);
        for (const auto& directory : aliasDirectories()) addAllowedRoot(directory);
    }

    std::string ImportManager::getCurrentFilePath() const
    {
        return currentFilePath;
    }

    void ImportManager::setCurrentFilePath(const std::string& path)
    {
        currentFilePath = path;
    }

    void ImportManager::setSearchPaths(const std::vector<std::string>& paths)
    {
        searchPaths = paths;
        forgetResolvedPaths();
    }

    void ImportManager::setPathAliases(const std::unordered_map<std::string, std::string>& aliases)
    {
        pathAliases = aliases;
        forgetResolvedPaths();
    }

    std::string ImportManager::resolvePath(const std::string& path)
    {
        // The directory of the importing file decides a relative path.
        const size_t dirEnd = currentFilePath.find_last_of("/\\");
        std::string key = dirEnd == std::string::npos ? std::string() : currentFilePath.substr(0, dirEnd);
        key += '\n';
        key += path;

        auto it = resolvedPathMemo.find(key);
        if (it != resolvedPathMemo.end())
        {
            return it->second;
        }
        std::string resolved = resolvePathUncached(path);
        resolvedPathMemo.emplace(std::move(key), resolved);
        return resolved;
    }

    std::string ImportManager::resolveImportPath(const ast::ImportNode& import)
    {
        try
        {
            const std::string resolved = resolvePath(import.getFilePath());
            requireSourceFile(resolved);
            return resolved;
        }
        catch (errors::ScriptException& e)
        {
            e.setLocation(import.getLocation());
            throw;
        }
    }

    std::string ImportManager::resolvePathUncached(const std::string& path)
    {
        std::string resolvedPath = path;

        // Path alias expansion (e.g., @core/utils.mt -> lib/core/utils.mt).
        if (!resolvedPath.empty() && resolvedPath[0] == '@')
        {
            size_t slashPos = resolvedPath.find('/');
            if (slashPos == std::string::npos)
            {
                slashPos = resolvedPath.find('\\');
            }

            std::string aliasName = (slashPos != std::string::npos)
                ? resolvedPath.substr(0, slashPos)
                : resolvedPath;

            auto it = pathAliases.find(aliasName);
            if (it != pathAliases.end())
            {
                std::string remainder = (slashPos != std::string::npos)
                    ? resolvedPath.substr(slashPos)
                    : "";
                resolvedPath = it->second + remainder;
            }
        }

        fs::path filePath(resolvedPath);

        // SECURITY: absolute paths are still allowed because some build
        // systems pass absolute paths into the import alias map, but they
        // must canonicalize to a location inside baseDirectory. Path
        // traversal attempts (/etc/passwd, C:\Windows\..., etc.) are
        // rejected by enforceWithinProjectRoot.
        if (!filePath.is_relative())
        {
            // Refused before it is looked for: what exists outside the root
            // is nobody's business.
            filePath = normalizeFilePath(filePath, true);
            enforceWithinProjectRoot(filePath, path);
            if (!fs::exists(filePath)) throw errors::FileException("File does not exist: " + path);
            return filePath.string();
        }

        // Try resolving relative to current file's directory first.
        if (!currentFilePath.empty())
        {
            fs::path currentFileDir = fs::path(currentFilePath).parent_path();
            fs::path candidate = currentFileDir / filePath;

            try
            {
                candidate = normalizeFilePath(candidate, true);
                if (fs::exists(candidate))
                {
                    enforceWithinProjectRoot(candidate, path);
                    return candidate.string();
                }
            }
            catch (const std::filesystem::filesystem_error&)
            {
            }
        }

        // Try resolving relative to base directory.
        {
            fs::path candidate = fs::path(baseDirectory) / filePath;

            try
            {
                candidate = normalizeFilePath(candidate, true);
                if (fs::exists(candidate))
                {
                    enforceWithinProjectRoot(candidate, path);
                    return candidate.string();
                }
            }
            catch (const std::filesystem::filesystem_error&)
            {
            }
        }

        // Try each configured search path.
        for (const auto& searchPath : searchPaths)
        {
            fs::path searchDir = fs::path(baseDirectory) / searchPath;
            fs::path candidate = searchDir / filePath;

            try
            {
                candidate = normalizeFilePath(candidate, true);
                if (fs::exists(candidate))
                {
                    enforceWithinProjectRoot(candidate, path);
                    return candidate.string();
                }
            }
            catch (const std::filesystem::filesystem_error&)
            {
            }
        }

        throw errors::FileException("File does not exist: " + path);
    }

    void ImportManager::enforceWithinProjectRoot(const fs::path& resolved,
                                                 const std::string& originalPath)
    {
        // Containment is opt-in: only enforced when explicit allowed root(s)
        // have been configured (via setProjectRoot/addAllowedRoot). Ad-hoc
        // scripts and tests run without any and skip the check entirely,
        // since their layouts often legitimately use ../ to reach shared
        // lib directories.
        if (allowedRoots.empty())
        {
            return;
        }

        fs::path canonicalResolved;
        try
        {
            canonicalResolved = fs::canonical(resolved);
        }
        catch (const std::filesystem::filesystem_error&)
        {
            canonicalResolved = fs::absolute(resolved).lexically_normal();
        }

        const auto contains = [&canonicalResolved](const std::string& root)
        {
            return isWithin(canonicalResolved, root);
        };
        if (std::any_of(allowedRoots.begin(), allowedRoots.end(), contains) ||
            std::any_of(trustedDirectories.begin(), trustedDirectories.end(), contains))
        {
            return;
        }

        throw errors::FileException(
            "Import path escapes project root: " + originalPath);
    }

    std::string ImportManager::resolvePathConsistently(const std::string& path)
    {
        auto it = consistentPathMemo.find(path);
        if (it != consistentPathMemo.end())
        {
            return it->second;
        }
        std::string resolved = resolvePathConsistentlyUncached(path);
        consistentPathMemo.emplace(path, resolved);
        return resolved;
    }

    std::string ImportManager::resolvePathConsistentlyUncached(const std::string& path)
    {
        fs::path filePath(path);

        // Relative paths resolve against the ORIGINAL base directory (not
        // the current file's directory), so evaluation-tracking keys stay
        // stable regardless of which file is being processed.
        if (filePath.is_relative())
        {
            filePath = fs::path(baseDirectory) / filePath;
        }

        filePath = normalizeFilePath(filePath, true);

        return filePath.string();
    }

    bool ImportManager::safeCheckInSet(const std::string& rawPath,
                                       const std::unordered_set<std::string>& set,
                                       bool useConsistentResolve)
    {
        try
        {
            std::string resolvedPath = useConsistentResolve ?
                resolvePathConsistently(rawPath) : resolvePath(rawPath);
            return set.find(resolvedPath) != set.end();
        }
        catch (...)
        {
            return false;
        }
    }

    std::filesystem::path ImportManager::normalizeFilePath(const std::filesystem::path& filePath,
                                                          bool allowFallback)
    {
        // Lexical normalization first — resolves . and .. components without
        // requiring the file to exist on disk.
        fs::path normalized = filePath.lexically_normal();

        if (allowFallback)
        {
            try
            {
                return fs::canonical(normalized);
            }
            catch (const std::filesystem::filesystem_error&)
            {
                // If canonical fails (file doesn't exist yet), at least
                // return an absolute path so caller can keep working.
                return fs::absolute(normalized);
            }
        }
        else
        {
            return fs::canonical(normalized);
        }
    }
}
