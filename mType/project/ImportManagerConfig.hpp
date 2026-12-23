#pragma once
#include "ProjectConfig.hpp"
#include "MtModulesManager.hpp"
#include "../services/ImportManager.hpp"
#include <exception>
#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>

namespace project
{
    /**
     * The aliases of a project by name, with absolute targets: a relative
     * <Alias Path> means the project's folder, whichever file uses it.
     * Precedence, lowest first: the workspace's, those of mt_modules/ (from
     * `mtpm install`), the project's own <Alias> entries.
     */
    inline std::unordered_map<std::string, std::string> mergedAliases(
        const ProjectConfig& config,
        const std::unordered_map<std::string, std::string>& workspaceAliases = {})
    {
        auto merged = workspaceAliases;
        try
        {
            packagemanager::MtModulesManager modulesMgr(config.projectRoot);
            for (const auto& [name, path] : modulesMgr.getAliases())
            {
                merged[name] = path;
            }
        }
        catch (const std::exception&)
        {
            // A broken mt_modules/ (permission denied, symlink loop) must not
            // block projects that do not use it.
        }
        for (const auto& [name, path] : config.imports.aliases)
        {
            merged[name] = path;
        }

        for (auto& [name, path] : merged)
        {
            path = (std::filesystem::path(config.projectRoot) / path).lexically_normal().string();
        }
        return merged;
    }

    /**
     * Configure an ImportManager from a ProjectConfig.
     * Shared by ProjectBuilder and DependencyGraphBuilder to avoid duplication.
     *
     * @param importManager        The import manager to configure
     * @param config               The project configuration
     * @param workspaceAliases     Aliases from the workspace (merged with project aliases)
     * @param additionalRoots      Additional allowed roots for workspace member imports
     */
    inline void configureImportManager(
        services::ImportManager& importManager,
        const ProjectConfig& config,
        const std::unordered_map<std::string, std::string>& workspaceAliases = {},
        const std::vector<std::string>& additionalRoots = {})
    {
        namespace fs = std::filesystem;

        importManager.setBaseDirectory(config.projectRoot);
        importManager.setProjectRoot(config.projectRoot);

        for (const auto& root : additionalRoots)
        {
            importManager.addAllowedRoot(root);
        }

        std::vector<std::string> absoluteSearchPaths;
        absoluteSearchPaths.reserve(config.imports.searchPaths.size());
        for (const auto& searchPath : config.imports.searchPaths)
        {
            fs::path absPath = fs::path(config.projectRoot) / searchPath;
            absoluteSearchPaths.push_back(absPath.string());
        }
        importManager.setSearchPaths(absoluteSearchPaths);

        importManager.setPathAliases(mergedAliases(config, workspaceAliases));
        importManager.allowDeclaredDirectories();
    }
}
