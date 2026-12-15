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

    // Compiles `scriptPath` to a temporary .mtc with an interpreter of its
    // own, runs the .mtc in another one (JIT on or off) and returns what it
    // printed, without the loader's banner.
    std::string runMtcCaptured(const std::string& scriptPath, bool jitEnabled);

    // `captured` without the "Executing bytecode..." banner a .mtc run
    // prints first (MYT-592).
    std::string stripMtcLoaderBanner(const std::string& captured);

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
