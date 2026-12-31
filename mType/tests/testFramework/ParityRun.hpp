#pragma once

#include <filesystem>
#include <string>
#include "InProcessLibraryConsumer.hpp"

// MYT-548: run one script several ways in this process and compare what each
// run printed byte for byte (the reflection parity suite: source, .mtc and a
// .mtcLib whose sources were removed).
namespace tests::testFramework
{
    // Runs `scriptPath` in an interpreter of its own (JIT on or off) and
    // returns what it printed.
    std::string runScriptCaptured(const std::string& scriptPath, bool jitEnabled);

    // The same for a script that may fail: the report of the error ends the
    // text, as the command line prints it.
    std::string runToReport(const std::string& scriptPath, bool jitEnabled);

    // Runs a script that must fail on both tiers, and throws unless each of
    // the texts is in what runToReport returns.
    void requireReport(const std::string& scriptPath, const std::vector<std::string>& expected);

    // Compiles `scriptPath` to a temporary .mtc with an interpreter of its
    // own, runs the .mtc in another one (JIT on or off) and returns what it
    // printed.
    std::string runMtcCaptured(const std::string& scriptPath, bool jitEnabled);

    // installLibrary on a temporary copy of the library project's folder,
    // which is deleted once the .mtcLib is installed: the consumer compiles
    // and runs with no route back to the library's sources. The copy and
    // the installed library are added to `cleanup`.
    std::filesystem::path installLibraryWithoutSources(const std::string& libraryProject,
                                                       const std::filesystem::path& consumerRoot,
                                                       RemoveOnExit& cleanup);

    // Throws, naming `what` and the first line that differs (with the lines
    // around it), unless `actual` equals `expected` byte for byte.
    void requireIdentical(const std::string& what, const std::string& expected, const std::string& actual);
}
