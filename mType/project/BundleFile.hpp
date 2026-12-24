#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace project
{
    struct ProjectConfig;

    /**
     * A temporary source file that imports every source file of a project, so
     * that they compile to one program. Removed with the object.
     */
    class BundleFile
    {
    public:
        explicit BundleFile(const ProjectConfig& config);
        ~BundleFile();
        BundleFile(const BundleFile&) = delete;
        BundleFile& operator=(const BundleFile&) = delete;

        const std::filesystem::path& path() const { return file; }

        // How it imports each source file: relative to the project's folder.
        const std::vector<std::string>& imports() const { return names; }

    private:
        std::filesystem::path file;
        std::vector<std::string> names;
    };
}
