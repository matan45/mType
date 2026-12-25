#include "ProjectConfigProvider.hpp"
#include "PathText.hpp"

#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace mtype::lsp {

namespace {

// project::fileWithExtension for a .mtproj, but in the UTF-8 paths of the
// language server: that one uses the ANSI code page on Windows, which throws
// for a name outside of it. A file named only `.mtproj` counts too.
std::optional<std::string> projectFileIn(const fs::path& directory)
{
    const fs::path extension = ".mtproj";
    std::error_code listing;
    for (fs::directory_iterator entry(directory, listing), end; !listing && entry != end; entry.increment(listing))
    {
        std::error_code status;  // a socket or a locked file is not a project
        if (entry->path().native().ends_with(extension.native()) && entry->is_regular_file(status))
        {
            return PathText::toUtf8(entry->path());
        }
    }
    return std::nullopt;
}

} // namespace

bool ProjectConfigProvider::loadFromWorkspace(const std::string& workspaceRoot)
{
    workspaceRoot_ = workspaceRoot;
    reload();
    return rulesOf(PathText::toPath(workspaceRoot))->isLoaded();
}

void ProjectConfigProvider::reload()
{
    rules_.clear();
}

std::shared_ptr<const ProjectImports> ProjectConfigProvider::configFor(const std::string& filePath) const
{
    return rulesOf(PathText::toPath(filePath).parent_path());
}

std::shared_ptr<const ProjectImports> ProjectConfigProvider::rulesOf(const fs::path& directory) const
{
    std::vector<std::string> below;  // the directories passed on the way up
    std::shared_ptr<const ProjectImports> rules = noProject_;
    // A relative path is that of an unsaved document, not of a folder.
    for (fs::path current = directory; current.is_absolute(); current = current.parent_path())
    {
        const std::string key = PathText::toUtf8(current);
        const auto known = rules_.find(key);
        if (known != rules_.end())
        {
            rules = known->second;
            break;
        }
        below.push_back(key);
        if (const auto file = projectFileIn(current))
        {
            rules = std::make_shared<const ProjectImports>(*file, workspaceRoot_);
            break;
        }
        if (current == current.parent_path()) break;
    }
    for (const auto& key : below) rules_[key] = rules;
    return rules;
}

} // namespace mtype::lsp
