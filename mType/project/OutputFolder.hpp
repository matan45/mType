#pragma once
#include <filesystem>
#include <optional>

namespace project
{
    struct ProjectConfig;

    /**
     * MYT-757: the folder that --clean deletes. A project file may name any
     * folder to build into; only one that is the project's own is deleted.
     */
    class OutputFolder
    {
    public:
        // Nothing when there is no such folder. Throws when it is a file, is not
        // below the project folder, also by a link, has the project's
        // libraries (libs), or has source or project files. Other files in it
        // are not looked at.
        static std::optional<std::filesystem::path> toRemove(const ProjectConfig& config);
    };
}
