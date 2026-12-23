#include "ControlFlowTestSuite.hpp"

#include "../../services/ScriptInterpreter.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace tests::testSuite
{
    namespace
    {
        namespace fs = std::filesystem;

        // A function per chain, each adding the box `b` `terms` times.
        std::string chains(int count, int terms)
        {
            const std::string boxes = fs::absolute("mType/tests/testFiles/lib/primitives/Int.mt").generic_string();
            std::string source = "import * from \"" + boxes + "\";\n";
            for (int c = 0; c < count; ++c)
            {
                source += "function chain" + std::to_string(c) + "(Int b): Int {\n    return b";
                for (int t = 1; t < terms; ++t) source += " + b";
                source += ";\n}\n";
            }
            return source;
        }

        struct ScratchFolder
        {
            fs::path path = fs::temp_directory_path() / "_mtype_chain_compile_time";
            ScratchFolder() { fs::create_directories(path); }
            ~ScratchFolder()
            {
                std::error_code ignored;
                fs::remove_all(path, ignored);
            }
        };

        double compileMs(const fs::path& source)
        {
            services::ScriptInterpreter compiler;
            const auto start = std::chrono::steady_clock::now();
            compiler.compileToFile(source.string(), source.string() + "c");
            return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        }

        // One long chain and the same number of operators in short ones. The
        // best of five alternating runs: load slows both.
        void checkLongChainCostsLikeShortOnes()
        {
            ScratchFolder scratch;
            const fs::path longChain = scratch.path / "long.mt";
            const fs::path shortChains = scratch.path / "short.mt";
            std::ofstream(longChain) << chains(1, 768);
            std::ofstream(shortChains) << chains(16, 48);

            double longMs = compileMs(longChain);
            double shortMs = compileMs(shortChains);
            for (int run = 0; run < 4; ++run)
            {
                longMs = std::min(longMs, compileMs(longChain));
                shortMs = std::min(shortMs, compileMs(shortChains));
            }
            if (longMs > 4 * shortMs)
            {
                throw std::runtime_error("a chain of 768 operands took " + std::to_string(longMs) +
                                         " ms, 16 chains of 48 took " + std::to_string(shortMs) + " ms");
            }
        }
    }

    void ControlFlowTestSuite::addChainCompileTimeTests()
    {
        addOutputVerificationTest("MYT-667 Operand Types Along A Chain", passPath + "chainOperandTypes.mt");
        addMtcRoundTripTest("MYT-667 Operand Types Along A Chain (.mtc)", passPath + "chainOperandTypes.mt");
        addCallbackTest("MYT-667 A Long Chain Compiles In Linear Time", "",
                        [](auto&) { checkLongChainCostsLikeShortOnes(); });
    }
}
