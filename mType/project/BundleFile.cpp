#include "BundleFile.hpp"
#include <fstream>
#include <system_error>
#include "ProjectConfig.hpp"

#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif

namespace project
{
    namespace fs = std::filesystem;

    BundleFile::BundleFile(const ProjectConfig& config)
        // The process id keeps builds that run at the same time apart.
        : file(fs::temp_directory_path() / ("_mtype_bundle_" + config.name + "_" + std::to_string(getpid()) + ".mt"))
    {
        std::ofstream out(file);
        for (const auto& sourceFile : config.resolvedSourceFiles)
        {
            // Forward slashes: in a string literal a backslash starts an
            // escape, so src\render\Foo.mt named another file (MYT-323).
            names.push_back(fs::relative(sourceFile, config.projectRoot).generic_string());
            out << "import * from \"" << names.back() << "\";\n";
        }
    }

    BundleFile::~BundleFile()
    {
        std::error_code ignored;
        fs::remove(file, ignored);
    }
}
