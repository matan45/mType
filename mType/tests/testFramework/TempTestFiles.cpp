#include "TempTestFiles.hpp"
#include <filesystem>
#include "TestTempDir.hpp"

namespace tests::testFramework
{
    namespace fs = std::filesystem;

    namespace
    {
        void copyFolder(const fs::path& from, const fs::path& to)
        {
            fs::create_directories(to);
            for (const auto& entry : fs::directory_iterator(from))
            {
                const std::string name = entry.path().filename().string();
                if (!entry.is_directory()) fs::copy_file(entry.path(), to / name);
                // What a build once wrote into the source tree is not a source.
                else if (name != "build" && name != "libs") copyFolder(entry.path(), to / name);
            }
        }
    }

    std::string TempTestFiles::copyOf(const std::string& folder)
    {
        const fs::path source = "mType/tests/testFiles";
        const fs::path copy = TestTempDir::path() / "testFiles";
        for (const std::string& name : {std::string("lib"), folder})
        {
            if (!fs::exists(copy / name)) copyFolder(source / name, copy / name);
        }
        return (copy / folder).generic_string() + "/";
    }
}
