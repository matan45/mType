#include "TestCase.hpp"
#include "TestTempDir.hpp"
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <system_error>
#include "../../services/ScriptInterpreter.hpp"

// MYT-592 (the mechanism MYT-531 asks for): an output fixture is compiled to
// a temporary .mtc by a separate interpreter, and the .mtc - not the source -
// runs in the test's interpreter, with the test's JIT setting. The output is
// verified against the same .expected as the source run.
namespace tests::testFramework
{
    namespace
    {
        // Removes the temporary file whatever way the run ends.
        struct TempFile
        {
            std::filesystem::path path;
            ~TempFile()
            {
                std::error_code ignored;
                std::filesystem::remove(path, ignored);
            }
        };

        // Compiling to a file says so; that is not the program's output.
        void compileQuietly(const std::string& source, const std::string& output, constants::ExecutionMode mode)
        {
            struct RestoreOutput
            {
                std::streambuf* previous;
                ~RestoreOutput() { std::cout.rdbuf(previous); }
            };
            std::ostringstream messages;
            const RestoreOutput restore{std::cout.rdbuf(messages.rdbuf())};
            services::ScriptInterpreter(mode).compileToFile(source, output);
        }
    }

    void TestCase::runThroughMtc(services::ScriptInterpreter& interpreter) const
    {
        namespace fs = std::filesystem;
        TempFile mtc{TestTempDir::path() /
                     ("mtc_roundtrip_" + fs::path(filePath).stem().string() + ".mtc")};
        compileQuietly(filePath, mtc.path.string(), executionMode);
        interpreter.runCompiledBytecode(mtc.path.string());
    }
}
