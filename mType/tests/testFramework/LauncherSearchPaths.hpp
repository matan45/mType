#pragma once
#include <string>
#include <vector>

namespace tests
{
    // Where the exe tests look for the launcher (mtype-launcher /
    // mtype-launcher-gui), relative to the repository root. The build of the
    // running test binary's own configuration comes first: a launcher left
    // over from the other configuration (an old Debug build with an older
    // bytecode format) used to be picked by a Release run, and every exe test
    // failed with "Bytecode file format version ... does not match".
    inline std::vector<std::string> launcherSearchPaths(const std::string& launcherStem,
                                                        const std::string& launcherName)
    {
#ifdef NDEBUG
        const std::string first = "Release";
        const std::string second = "Debug";
#else
        const std::string first = "Debug";
        const std::string second = "Release";
#endif
        return {
            "bin/mType/" + first + "/x64/" + launcherName,
            "bin/" + launcherStem + "/" + first + "/x64/" + launcherName,
            "bin/mType/" + second + "/x64/" + launcherName,
            "bin/" + launcherStem + "/" + second + "/x64/" + launcherName,
        };
    }
}
