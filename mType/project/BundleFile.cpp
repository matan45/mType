#include "BundleFile.hpp"
#include <atomic>
#include <fstream>
#include <stdexcept>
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

    namespace
    {
        // Without the project's name, which may have characters that no file
        // name has (`@scope/lib`). The process id and the number keep builds
        // that run at the same time apart.
        fs::path temporaryFile()
        {
            static std::atomic<unsigned> number{0};
            return fs::temp_directory_path() /
                   ("_mtype_bundle_" + std::to_string(getpid()) + "_" + std::to_string(number++) + ".mt");
        }
    }

    BundleFile::BundleFile(const ProjectConfig& config)
        : file(temporaryFile())
    {
        std::ofstream out(file);
        for (const auto& sourceFile : config.resolvedSourceFiles)
        {
            // Forward slashes: in a string literal a backslash starts an
            // escape, so src\render\Foo.mt named another file (MYT-323).
            names.push_back(fs::relative(sourceFile, config.projectRoot).generic_string());
            out << "import * from \"" << names.back() << "\";\n";
        }
        out.close();
        if (!out)
        {
            throw std::runtime_error("Could not write the temporary file " + file.string());
        }
    }

    BundleFile::~BundleFile()
    {
        std::error_code ignored;
        fs::remove(file, ignored);
    }
}
