#include "TestCase.hpp"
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

        constexpr const char* kLoaderBannerEnd = "Executing bytecode...";
    }

    void TestCase::runThroughMtc(services::ScriptInterpreter& interpreter) const
    {
        namespace fs = std::filesystem;
        TempFile mtc{fs::temp_directory_path() /
                     ("mtc_roundtrip_" + fs::path(filePath).stem().string() + ".mtc")};
        {
            services::ScriptInterpreter compiler(executionMode);
            compiler.compileToFile(filePath, mtc.path.string());
        }
        interpreter.runCompiledBytecode(mtc.path.string());
    }

    std::string TestCase::stripMtcLoaderBanner(const std::string& captured)
    {
        const size_t marker = captured.find(kLoaderBannerEnd);
        if (marker == std::string::npos)
        {
            return captured;
        }
        size_t start = captured.find('\n', marker);
        if (start == std::string::npos)
        {
            return std::string();
        }
        while (start < captured.size() && (captured[start] == '\n' || captured[start] == '\r'))
        {
            ++start;
        }
        return captured.substr(start);
    }
}
