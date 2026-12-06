#include "CollectionsTestSuite.hpp"
#include "../testFramework/LauncherSearchPaths.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../services/ScriptAPI.hpp"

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
            "parityNullableTerminals.mt", "parityLambdaCapture.mt",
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

        std::string findLauncher()
        {
#ifdef _WIN32
            const std::string launcherName = "mtype-launcher.exe";
#else
            const std::string launcherName = "mtype-launcher";
#endif
            for (const auto& candidate : ::tests::launcherSearchPaths("mtype-launcher", launcherName))
                if (fs::exists(candidate)) return candidate;
            throw std::runtime_error("SKIP: mtype-launcher not found (build it first)");
        }

        std::string runAndCapture(const std::string& exePath)
        {
            const std::string command = "\"" + exePath + "\" 2>&1";
#ifdef _WIN32
            FILE* pipe = _popen(command.c_str(), "r");
#else
            FILE* pipe = popen(command.c_str(), "r");
#endif
            if (!pipe) throw std::runtime_error("cannot run " + exePath);
            std::string output;
            char buffer[256];
            while (fgets(buffer, sizeof(buffer), pipe)) output += buffer;
#ifdef _WIN32
            _pclose(pipe);
#else
            pclose(pipe);
#endif
            return output;
        }

        // Removes the listed build outputs however the test ends.
        struct RemoveOnExit
        {
            std::vector<fs::path> paths;
            ~RemoveOnExit()
            {
                std::error_code ignored;
                for (const auto& path : paths) fs::remove_all(path, ignored);
            }
        };

        // Builds parity/lib as ParityLib.mtcLib, places it in the consumer's
        // libs/, builds the consumer exe against it, runs it and compares the
        // output with <consumer>.expected. Build outputs are removed.
        void runLibraryConsumer(const std::string& consumerDir, const std::string& consumerName)
        {
            RemoveOnExit cleanup;
            project::ProjectConfigParser parser;
            auto libConfig = parser.parse(kParity + "lib/ParityLib.mtproj");
            if (!libConfig) throw std::runtime_error("cannot parse ParityLib.mtproj");
            const fs::path libOut = fs::path(libConfig->projectRoot) / libConfig->output.directory;
            cleanup.paths.push_back(libOut);
            fs::create_directories(libOut);
            const std::string libPath = (libOut / "ParityLib.mtcLib").string();
            auto libResult = project::ProjectBuilder().buildLibrary(*libConfig, libPath);
            if (!libResult.success)
                throw std::runtime_error("ParityLib build failed: " +
                                         (libResult.errors.empty() ? "unknown" : libResult.errors[0]));

            const fs::path consumerRoot = kParity + consumerDir;
            cleanup.paths.push_back(consumerRoot / "libs");
            fs::create_directories(consumerRoot / "libs");
            fs::copy_file(libPath, consumerRoot / "libs" / "ParityLib.mtcLib", fs::copy_options::overwrite_existing);
            auto config = parser.parse((consumerRoot / (consumerName + ".mtproj")).string());
            if (!config) throw std::runtime_error("cannot parse " + consumerName + ".mtproj");
            const fs::path out = fs::path(config->projectRoot) / config->output.directory;
            cleanup.paths.push_back(out);
#ifdef _WIN32
            const std::string exePath = (out / (consumerName + ".exe")).string();
#else
            const std::string exePath = (out / consumerName).string();
#endif
            auto result = project::ProjectBuilder().buildExecutable(*config, exePath, findLauncher());
            if (!result.success)
                throw std::runtime_error(consumerName + " build failed: " +
                                         (result.errors.empty() ? "unknown" : result.errors[0]));

            const std::string actual = normalize(runAndCapture(exePath));
            const std::string expected = normalize(readFile(consumerRoot / (consumerName + ".expected")));
            if (actual != expected)
                throw std::runtime_error(consumerName + " output differs from the source run.\n\nExpected:\n" +
                                         expected + "\nActual:\n" + actual);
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
        addExeTest("MYT-592 Parity Exe From Source", kParity + "exe/ParityExe.mtproj");
        // Red until MYT-636 (kept as the canary, not skipped): from the
        // .mtcLib the consumer stops silently, exit code 0, in
        // streamPipelineCollect (map(x -> new Int(...))); merge with
        // `(a, b) -> a + b` stops it the same way. filter, computeIfAbsent
        // and merge with new Int(a.getValue() + b.getValue()) work. The lines
        // before it already match, including "native store: Int key true,
        // user key false" (AC3).
        addCallbackTest("MYT-592 Parity .mtcLib Consumer Exe (MYT-636 canary)", "",
                        [](services::ScriptAPI&) { runLibraryConsumer("consumer", "ParityConsumer"); });
    }
}
