#include "OutputFolder.hpp"
#include <stdexcept>
#include <string>
#include "ProjectConfig.hpp"

namespace project
{
    namespace fs = std::filesystem;

    namespace
    {
        // Of both, links and junctions are resolved: a folder is where its
        // files are.
        bool isBelow(const fs::path& folder, const fs::path& root)
        {
            const fs::path relative = fs::canonical(folder).lexically_relative(fs::canonical(root));
            return !relative.empty() && relative != "." && *relative.begin() != "..";
        }

        // A source or project file; a build writes none.
        std::optional<fs::path> sourceFileIn(const fs::path& folder)
        {
            for (const auto& entry : fs::recursive_directory_iterator(folder))
            {
                const fs::path extension = entry.path().extension();
                if (extension == ".mt" || extension == ".mtproj" || extension == ".mtworkspace") return entry.path();
            }
            return std::nullopt;
        }
    }

    std::optional<fs::path> OutputFolder::toRemove(const ProjectConfig& config)
    {
        const fs::path folder = fs::path(config.projectRoot) / config.output.directory;
        if (!fs::exists(folder)) return std::nullopt;

        const std::string refused = "Cannot clean project '" + config.name + "': its output folder " + folder.string();
        if (!fs::is_directory(folder)) throw std::runtime_error(refused + " is a file");
        if (!isBelow(folder, config.projectRoot))
        {
            throw std::runtime_error(refused + " is not below the project folder. Delete what the build wrote yourself");
        }
        const fs::path libraries = fs::path(config.projectRoot) / "libs";
        if (fs::exists(libraries) && (fs::equivalent(folder, libraries) || isBelow(libraries, folder)))
        {
            throw std::runtime_error(refused + " has the libraries of the project: " + libraries.string());
        }
        if (const auto source = sourceFileIn(folder))
        {
            throw std::runtime_error(refused + " has a file that no build writes: " + source->string());
        }
        return folder;
    }
}
