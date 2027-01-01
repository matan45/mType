#pragma once

#include <filesystem>
#include <string>
#include <vector>
#include "../../value/ValueType.hpp"

namespace services
{
    class ScriptInterpreter;
}

// Runs a project that depends on a precompiled .mtcLib the way the exe
// launcher does, but in the test's own process, so in the tier the test runs
// in (MYT-636; shared by the MYT-592 parity tests and the MYT-538 reflection
// canaries).
namespace tests::testFramework
{
    // Removes the listed paths however the test ends.
    struct RemoveOnExit
    {
        std::vector<std::filesystem::path> paths;
        ~RemoveOnExit();
    };

    // Builds the library project `libraryProject` (an .mtproj) as
    // <Name>.mtcLib and copies it into `consumerRoot`/libs. The build output
    // and libs/ are added to `cleanup`. Returns the copy. Both projects belong
    // in the temporary folder (TempTestFiles).
    std::filesystem::path installLibrary(const std::string& libraryProject,
                                         const std::filesystem::path& consumerRoot,
                                         RemoveOnExit& cleanup);

    // Compiles `consumerProject` (an .mtproj next to the installed library's
    // libs/) against the library, loads both, runs the static initializers,
    // then calls the static method `className`.`method`(args) and runs the
    // event loop to its end. Returns what the run printed. completeFirst:
    // loads the program as a .mtc is that loads its libraries itself,
    // completed before them.
    std::string runConsumerInProcess(services::ScriptInterpreter& interp,
                                     const std::string& consumerProject,
                                     const std::filesystem::path& library,
                                     const std::string& className,
                                     const std::string& method,
                                     const std::vector<value::Value>& args,
                                     bool completeFirst = false);
}
