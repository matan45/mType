#include "CollectionsTestSuite.hpp"
#include "../testFramework/LauncherSearchPaths.hpp"
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../testFramework/LibraryConsumerExe.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>
#include <iostream>
#include <memory>
#include <sstream>
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/NativeArray.hpp"

// MYT-592: collections and streams give the same results from source, from
// .mtc bytecode, against a library precompiled to .mtcLib, and as an exe.
// One workload file (testFiles/parity/lib/src/Parity.mt) runs in each form:
//   source  - parity/pass/parity*.mt                (addOutputVerificationTest)
//   .mtc    - the same scripts compiled to .mtc      (addMtcRoundTripTest)
//   exe     - parity/exe, compiled from source       (addExeTest)
//   .mtcLib - parity/lib built as ParityLib.mtcLib and called from the
//             parity/consumer exe                    (callback below)
// Every form prints the same lines; the .expected files hold them once per
// script and concatenated for the two projects.
namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        namespace fs = std::filesystem;

        const std::string kParity = "mType/tests/testFiles/parity/";
        // Full file names, so tooling that looks for a fixture's registration
        // by name finds them.
        const char* const kWorkloads[] = {
            "parityCollectionsCore.mt", "parityHashMapNativeAndUserKey.mt", "parityStreamPipelineCollect.mt",
            "parityNullableTerminals.mt", "parityLambdaCapture.mt", "parityLibraryLambdas.mt",
        };

        std::string readFile(const fs::path& path)
        {
            std::ifstream in(path, std::ios::binary);
            if (!in.good()) throw std::runtime_error("cannot read " + path.string());
            return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        }

        // Lines without '\r', trailing blanks and blank lines.
        std::string normalize(const std::string& text)
        {
            std::string out;
            std::string line;
            auto flush = [&]() {
                while (!line.empty() && (line.back() == ' ' || line.back() == '\t')) line.pop_back();
                if (!line.empty()) out += line + "\n";
                line.clear();
            };
            for (char c : text)
            {
                if (c == '\r') continue;
                if (c == '\n') flush();
                else line += c;
            }
            flush();
            return out;
        }

        // Builds parity/lib as ParityLib.mtcLib and places it in the
        // consumer's libs/ (both removed by `cleanup`). Returns the copy.
        fs::path installParityLib(const fs::path& consumerRoot, RemoveOnExit& cleanup)
        {
            return installLibrary(TempTestFiles::copyOf("parity") + "lib/ParityLib.mtproj", consumerRoot, cleanup);
        }

        void requireSameOutput(const std::string& consumerName, const fs::path& consumerRoot, const std::string& output)
        {
            const std::string actual = normalize(output);
            const std::string expected = normalize(readFile(consumerRoot / (consumerName + ".expected")));
            if (actual != expected)
                throw std::runtime_error(consumerName + " output differs from the source run.\n\nExpected:\n" +
                                         expected + "\nActual:\n" + actual);
        }

        // MYT-636: what the exe launcher does with its embedded program, in
        // this process and so in the tier the test runs in (the launcher
        // runs without the JIT): the consumer compiled against the
        // .mtcLib, the library loaded beside it, static initializers, then
        // App.main.
        void runLibraryConsumerInProcess(services::ScriptInterpreter& interp, const std::string& consumerDir,
                                         const std::string& consumerName)
        {
            RemoveOnExit cleanup;
            const fs::path consumerRoot = TempTestFiles::copyOf("parity") + consumerDir;
            const fs::path library = installParityLib(consumerRoot, cleanup);
            value::Value args = std::make_shared<value::NativeArray>(0, value::ValueType::STRING);
            const std::string output = runConsumerInProcess(
                interp, (consumerRoot / (consumerName + ".mtproj")).string(), library, "App", "main", {args});
            requireSameOutput(consumerName, consumerRoot, output);
        }

        // Builds parity/lib as ParityLib.mtcLib, places it in the consumer's
        // libs/, builds the consumer exe against it, runs it and compares the
        // output with <consumer>.expected. Build outputs are removed.
        void runLibraryConsumer(const std::string& consumerDir, const std::string& consumerName)
        {
            RemoveOnExit cleanup;
            const fs::path consumerRoot = TempTestFiles::copyOf("parity") + consumerDir;
            installParityLib(consumerRoot, cleanup);
            requireSameOutput(consumerName, consumerRoot,
                              runConsumerExe((consumerRoot / (consumerName + ".mtproj")).string(), cleanup));
        }
    }

    void CollectionsTestSuite::setupParityTests()
    {
        // === MYT-592 PARITY: SOURCE, .mtc, .mtcLib, EXE ===
        for (const char* workload : kWorkloads)
        {
            const std::string path = kParity + "pass/" + workload;
            const std::string name = fs::path(workload).stem().string();
            addOutputVerificationTest("MYT-592 Parity Source: " + name, path);
            addMtcRoundTripTest("MYT-592 Parity .mtc: " + name, path);
        }
        // MYT-726: keys that differ only in an inherited field.
        addOutputVerificationTest("MYT-726 Inherited Keys", "mType/tests/testFiles/collections/pass/myt726InheritedKeys.mt");
        addExeTest("MYT-592 Parity Exe From Source", kParity + "exe/ParityExe.mtproj");
        // MYT-636: a lambda of the .mtcLib that called anything continued in
        // the consumer's program after the call returned, and the exe ended
        // silently with exit code 0 (from `(a, b) -> a + b` in merge on).
        // parityLibraryLambdas runs lambdas across the boundary both ways.
        addCallbackTest("MYT-592 Parity .mtcLib Consumer Exe", "",
                        [](services::ScriptAPI&) { runLibraryConsumer("consumer", "ParityConsumer"); });
        addInterpreterCallbackTest("MYT-636 Parity .mtcLib Consumer In Process", "",
                                   [](services::ScriptInterpreter& interp) {
                                       runLibraryConsumerInProcess(interp, "consumer", "ParityConsumer");
                                   });
    }
}
