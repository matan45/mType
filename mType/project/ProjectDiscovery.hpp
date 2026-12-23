#pragma once
#include <string>
#include <optional>
#include <variant>
#include <filesystem>
#include <system_error>

namespace project
{
    enum class DiscoveryType
    {
        PROJECT,
        WORKSPACE
    };

    struct DiscoveryResult
    {
        DiscoveryType type;
        std::string path;
    };

    /**
     * The first `<name><extension>` file in `directory`. An entry or a folder
     * that cannot be read (a socket, no permission) is skipped: it must not
     * hide the project file beside or above it (MYT-718).
     */
    inline std::optional<std::string> fileWithExtension(const std::filesystem::path& directory,
                                                        const std::string& extension)
    {
        std::error_code listing;
        std::filesystem::directory_iterator entry(directory, listing);
        for (; !listing && entry != std::filesystem::directory_iterator(); entry.increment(listing))
        {
            std::error_code status;
            const std::string filename = entry->path().filename().string();
            if (filename.size() > extension.size() && filename.ends_with(extension) &&
                entry->is_regular_file(status))
            {
                return entry->path().string();
            }
        }
        return std::nullopt;
    }

    /**
     * Walk up directories from startDir looking for .mtworkspace first,
     * then .mtproj at each level. Returns the first match found.
     */
    inline std::optional<DiscoveryResult> findProjectOrWorkspace(const std::string& startDir = ".")
    {
        std::filesystem::path current = std::filesystem::absolute(startDir);

        while (true)
        {
            if (auto workspacePath = fileWithExtension(current, ".mtworkspace"))
            {
                return DiscoveryResult{DiscoveryType::WORKSPACE, *workspacePath};
            }

            if (auto projectPath = fileWithExtension(current, ".mtproj"))
            {
                return DiscoveryResult{DiscoveryType::PROJECT, *projectPath};
            }

            auto parent = current.parent_path();
            if (parent == current)
            {
                break;
            }
            current = parent;
        }

        return std::nullopt;
    }
}
