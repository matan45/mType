#pragma once

#include <string>
#include "InProcessLibraryConsumer.hpp"

namespace tests::testFramework
{
    struct ProgramRun
    {
        std::string output;  // stderr included
        int exitCode;
    };

    // Runs a command line: a program and its arguments, each quoted.
    ProgramRun runProgram(const std::string& command);

    // The same, for who needs only what it printed.
    std::string captureOutput(const std::string& command);

    // Builds the exe of `project` (an .mtproj) and runs it. The build output is
    // added to `cleanup`. A missing launcher skips the test.
    ProgramRun runProjectExe(const std::string& project, RemoveOnExit& cleanup);

    // What the exe of `consumerProject` printed; its libraries are installed in
    // the libs/ beside it.
    std::string runConsumerExe(const std::string& consumerProject, RemoveOnExit& cleanup);
}
