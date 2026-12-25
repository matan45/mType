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
        // Nothing when there is no such folder. Throws when it is not below the
        // project folder, also by a link, or has files that no build writes.
        static std::optional<std::filesystem::path> toRemove(const ProjectConfig& config);
    };
}
