#pragma once

#include "ProjectImports.hpp"

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

namespace mtype::lsp {

/**
 * Which .mtproj counts for a file: the nearest one upwards from it, as for the
 * compiler (project::ProjectConfigParser::findProject). A workspace may hold
 * several projects, one inside another, or be a folder inside a project
 * (MYT-756).
 */
class ProjectConfigProvider {
public:
    /**
     * The folder the client opened: what lies below it may be read, whatever
     * project a file belongs to. True when the folder itself has a project.
     */
    bool loadFromWorkspace(const std::string& workspaceRoot);

    /** Reads every .mtproj and mt_modules/ again when it is needed next. */
    void reload();

    /**
     * The import rules for `filePath` and all it imports; never null. The same
     * object for all files of a project until reload().
     */
    std::shared_ptr<const ProjectImports> configFor(const std::string& filePath) const;

private:
    std::shared_ptr<const ProjectImports> rulesOf(const std::filesystem::path& directory) const;

    std::string workspaceRoot_;
    std::shared_ptr<const ProjectImports> noProject_ = std::make_shared<const ProjectImports>();
    // By directory, for each one asked for and those above it.
    mutable std::unordered_map<std::string, std::shared_ptr<const ProjectImports>> rules_;
};

} // namespace mtype::lsp
