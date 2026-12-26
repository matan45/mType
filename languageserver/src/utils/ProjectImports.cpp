#include "ProjectImports.hpp"
#include "PathText.hpp"
// MYT-309 — relative include so the build works even if the `packagemanager/src`
// includedir hasn't been re-emitted by premake yet. The header sits at
// packagemanager/src/, three levels up from languageserver/src/utils/.
#include "MtModulesManager.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <regex>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace mtype::lsp {

namespace {

// Whether `path` is `folder` or below it, whatever links and `..` are on the
// way (a package may be a link to anywhere).
bool isWithin(const fs::path& path, const std::string& folder)
{
    if (folder.empty()) return false;
    std::error_code failed;
    const fs::path inner = fs::weakly_canonical(path, failed);
    if (failed) return false;
    fs::path outer = fs::weakly_canonical(PathText::toPath(folder), failed);
    if (failed) return false;
    if (!outer.has_filename()) outer = outer.parent_path();  // written with a `/` at the end
    return std::mismatch(outer.begin(), outer.end(), inner.begin(), inner.end()).first == outer.end();
}

// The alias that an import path starts with, "" when it has none.
std::string aliasIn(const std::string& importPath)
{
    if (importPath.empty() || importPath[0] != '@') return "";
    return importPath.substr(0, importPath.find_first_of("/\\"));
}

} // namespace

ProjectImports::ProjectImports(const std::string& projectFile, const std::string& workspaceRoot)
    : projectFile_(projectFile),
      projectRoot_(PathText::toUtf8(PathText::toPath(projectFile).parent_path())),
      workspaceRoot_(workspaceRoot)
{
    addPackageAliases();
    readProjectFile();
}

// The last one of a name counts, also when it is left out.
void ProjectImports::addAlias(const std::string& name, const fs::path& path, const std::string& what)
{
    aliases_.erase(name);
    ignoredAliases_.erase(name);
    if (mayRead(path, what)) aliases_[name] = PathText::toUtf8(path);
    else ignoredAliases_.insert(name);
}

bool ProjectImports::mayRead(const fs::path& path, const std::string& what) const
{
    if (isWithin(path, projectRoot_) || isWithin(path, workspaceRoot_)) return true;
    std::cerr << "[mType LSP] Ignoring " << what << " outside of the project and the workspace: "
              << PathText::toUtf8(path) << std::endl;
    return false;
}

void ProjectImports::readProjectFile()
{
    try
    {
        std::ifstream file(PathText::toPath(projectFile_));
        if (!file.is_open()) return;
        std::stringstream buffer;
        buffer << file.rdbuf();
        const std::string content = buffer.str();
        const fs::path root = PathText::toPath(projectRoot_);
        const std::sregex_iterator end;

        const std::regex searchPath("<SearchPath>(.*?)</SearchPath>");
        for (std::sregex_iterator it(content.begin(), content.end(), searchPath); it != end; ++it)
        {
            const std::string written = (*it)[1].str();
            if (written.empty()) continue;
            const fs::path path = (root / PathText::toPath(written)).lexically_normal();
            if (mayRead(path, "search path")) searchPaths_.push_back(PathText::toUtf8(path));
            else ignoredSearchPath_ = true;
        }

        const std::regex alias("<Alias\\s+Name=\"([^\"]+)\"\\s+Path=\"([^\"]+)\"\\s*/>");
        for (std::sregex_iterator it(content.begin(), content.end(), alias); it != end; ++it)
        {
            const std::string name = (*it)[1].str();
            const fs::path path = (root / PathText::toPath((*it)[2].str())).lexically_normal();
            addAlias(name, path, "alias " + name);
        }
        loaded_ = true;
    }
    catch (const std::exception& e)
    {
        std::cerr << "[mType LSP] Error parsing " << projectFile_ << ": " << e.what() << std::endl;
    }
}

void ProjectImports::addPackageAliases()
{
    try
    {
        // The package manager takes and returns paths in the platform's narrow
        // encoding (the ANSI code page on Windows).
        packagemanager::MtModulesManager packages(PathText::toPath(projectRoot_).string());
        for (const auto& [nativeName, nativePath] : packages.getAliases())
        {
            const std::string name = PathText::toUtf8(fs::path(nativeName));
            addAlias(name, fs::path(nativePath), "package " + name);
        }
    }
    catch (const std::exception& e)
    {
        // A corrupt mt_modules/ (permission denied, malformed mtpkg.json,
        // symlink loop) must not kill the rest of the project config — log
        // and continue without those aliases.
        std::cerr << "[mType LSP] Failed to scan mt_modules/: " << e.what() << std::endl;
    }
}

std::string ProjectImports::resolveImport(const std::string& baseDir, const std::string& importPath) const
{
    std::string expanded = importPath;
    const std::string name = aliasIn(importPath);
    const auto alias = aliases_.find(name);
    if (alias != aliases_.end()) expanded = alias->second + importPath.substr(name.size());

    const fs::path path = PathText::toPath(expanded);
    std::vector<std::string> folders;
    if (path.is_relative())
    {
        folders.push_back(baseDir);
        if (!projectRoot_.empty()) folders.push_back(projectRoot_);
        folders.insert(folders.end(), searchPaths_.begin(), searchPaths_.end());
    }
    else
    {
        folders.emplace_back();  // `"" / path` is the path
    }
    for (const auto& folder : folders)
    {
        const fs::path candidate = (PathText::toPath(folder) / path).lexically_normal();
        std::error_code failed;
        if (fs::exists(candidate, failed)) return PathText::toUtf8(candidate);
    }
    return "";
}

bool ProjectImports::mayBeOutside(const std::string& importPath) const
{
    const std::string alias = aliasIn(importPath);
    if (ignoredAliases_.count(alias) > 0) return true;
    // A path is looked for in the search paths unless it is an absolute one.
    return ignoredSearchPath_ && aliases_.count(alias) == 0 && PathText::toPath(importPath).is_relative();
}

} // namespace mtype::lsp
