#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace mtype::lsp {

/**
 * The import rules of one .mtproj: its search paths, its aliases, the
 * libraries that it lists, and the packages in the mt_modules/ beside it. Its
 * entries are those the compiler reads (project::ProjectConfigParser).
 */
class ProjectImports {
public:
    /** The rules of files that belong to no project. */
    ProjectImports() = default;

    /**
     * Reads `projectFile`. Only paths below its folder or below
     * `workspaceRoot` (may be empty) count; see ignoredOutsidePaths.
     */
    ProjectImports(const std::string& projectFile, const std::string& workspaceRoot);

    /** False without a project, and when its file is broken or can't be read. */
    bool isLoaded() const { return loaded_; }

    /** The .mtproj, "" without one. */
    const std::string& getProjectFile() const { return projectFile_; }

    /** The folder of the .mtproj, "" without one. */
    const std::string& getProjectRoot() const { return projectRoot_; }

    /** Absolute, in the order of the .mtproj. */
    const std::vector<std::string>& getSearchPaths() const { return searchPaths_; }

    /** Alias -> absolute folder, e.g. @core -> /abs/path/src/core. */
    const std::unordered_map<std::string, std::string>& getAliases() const { return aliases_; }

    /** The name in the .mtproj, "" without one. */
    const std::string& getProjectName() const { return projectName_; }

    /** MYT-757 — the names of the <Package>s: what `import lib` may name. */
    const std::unordered_set<std::string>& getLibraries() const { return libraries_; }

    /**
     * MYT-718 — the .mtproj names a search path or alias outside of what the
     * language server may read. The compiler reads it, so "not found" is not
     * certain here.
     */
    bool ignoredOutsidePaths() const { return ignoredSearchPath_ || !ignoredAliases_.empty(); }

    /**
     * MYT-756 — whether `importPath`, which resolveImport does not find, may
     * name a file in one of those paths: it uses an alias that was left out, or
     * would be looked for in a search path that was.
     */
    bool mayBeOutside(const std::string& importPath) const;

    /**
     * The absolute path of the file or folder that `importPath` names in a
     * file in `baseDir`, by alias, relative to `baseDir`, to the project's
     * folder and to the search paths; "" when nothing is there.
     */
    std::string resolveImport(const std::string& baseDir, const std::string& importPath) const;

private:
    // MYT-309 — a @pkg alias for each package in mt_modules/. Before the
    // .mtproj, whose <Alias> entries win: ProjectBuilder::buildMergedAliases.
    void addPackageAliases();
    void readProjectFile();
    void addAlias(const std::string& name, const std::filesystem::path& path, const std::string& what);
    bool mayRead(const std::filesystem::path& path, const std::string& what) const;

    std::string projectFile_;
    std::string projectRoot_;
    std::string workspaceRoot_;
    std::vector<std::string> searchPaths_;
    std::unordered_map<std::string, std::string> aliases_;
    std::unordered_set<std::string> ignoredAliases_;
    std::string projectName_;
    std::unordered_set<std::string> libraries_;
    bool loaded_ = false;
    bool ignoredSearchPath_ = false;
};

} // namespace mtype::lsp
