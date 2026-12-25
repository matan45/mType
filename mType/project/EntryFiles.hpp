#pragma once
#include <string>
#include <unordered_map>
#include <vector>

namespace services
{
    class ParsedFiles;
}

namespace project
{
    struct ProjectConfig;

    /**
     * MYT-757: the source files of a project that a run starts with. A .mtc
     * has the classes of every file that its source imports, so one of any
     * other file repeats what theirs have and runs nothing.
     */
    class EntryFiles
    {
    public:
        // The others, out of config.resolvedSourceFiles: a file with no
        // statement of its own that another file of the project imports.
        static std::vector<std::string> others(
            const ProjectConfig& config,
            const std::unordered_map<std::string, std::string>& workspaceAliases,
            const std::vector<std::string>& additionalRoots,
            services::ParsedFiles& parsedFiles);
    };
}
