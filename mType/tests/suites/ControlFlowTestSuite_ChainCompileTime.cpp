#include "ControlFlowTestSuite.hpp"

#include "../../services/ScriptInterpreter.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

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

        // A function per chain, each a stream pipeline of `calls` map() calls.
        std::string pipelines(int count, int calls)
        {
            const std::string lib = fs::absolute("mType/tests/testFiles/lib").generic_string();
            std::string source;
            for (const std::string file : {"primitives/Int", "collections/ArrayList", "stream/Streams"})
            {
                source += "import * from \"" + lib + "/" + file + ".mt\";\n";
            }
            for (int p = 0; p < count; ++p)
            {
                source += "function pipeline" + std::to_string(p) + "(ArrayList<Int> a): int {\n    return a.stream()";
                for (int c = 0; c < calls; ++c) source += ".map(x -> new Int(x.getValue() + 1))";
                source += ".count();\n}\n";
            }
            return source;
        }

        // Functions that each call the one before.
        std::string functions(int count, const std::string& name)
        {
            std::string source = "function " + name + "0(int x): int { return x; }\n";
            for (int f = 1; f < count; ++f)
            {
                source += "function " + name + std::to_string(f) + "(int x): int { return " + name +
                          std::to_string(f - 1) + "(x) + 1; }\n";
            }
            return source;
        }

        const std::string ITEM = "class Item {\n"
                                 "    public constructor() {}\n"
                                 "    public function self(Item i): Item { return i; }\n"
                                 "    public function pick(Item i): Item { return i; }\n"
                                 "    public function pick(int i): int { return i; }\n"
                                 "}\n"
                                 "class Special extends Item {\n"
                                 "    public constructor() : super() {}\n"
                                 "}\n";

        // `open` `depth` times around `innermost`, closed as often.
        std::string nested(const std::string& open, int depth, const std::string& innermost, const std::string& close)
        {
            std::string expression;
            for (int d = 0; d < depth; ++d) expression += open;
            expression += innermost;
            for (int d = 0; d < depth; ++d) expression += close;
            return expression;
        }

        // A function per copy, each evaluating `expression`.
        std::string evaluations(int count, const std::string& type, const std::string& expression)
        {
            std::string source = ITEM;
            for (int c = 0; c < count; ++c)
            {
                source += "function f" + std::to_string(c) + "(Special o, Item? k, int n): " + type +
                          " {\n    return " + expression + ";\n}\n";
            }
            return source;
        }

        // The argument of each call assigns what the call inside it returns.
        std::string assigningCalls(int count, int depth)
        {
            return evaluations(count, "Item", nested("o.self(k = ", depth, "o", ")"));
        }

        std::string overloadedCalls(int count, int depth)
        {
            return evaluations(count, "Item", nested("o.pick(", depth, "o", ")"));
        }

        std::string conditions(int count, int terms)
        {
            return evaluations(count, "bool", nested("k != null && ", terms, "n > 0", ""));
        }

        std::string conditionals(int count, int depth)
        {
            return evaluations(count, "Item", nested("k != null ? k : ", depth, "o", ""));
        }

        // Functions with `variables` variables known to hold a value, and as
        // many calls.
        std::string knownVariables(int count, int variables)
        {
            std::string source = ITEM;
            for (int c = 0; c < count; ++c)
            {
                source += "function f" + std::to_string(c) + "(Special o): void {\n";
                for (int v = 0; v < variables; ++v)
                {
                    source += "    Item? v" + std::to_string(v) + " = o.self(o);\n";
                }
                source += "}\n";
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

        // One large program and the same amount of code in small pieces. The
        // best of five alternating runs: load slows both.
        void checkCostsLikePieces(const std::string& what, const std::string& large,
                                  const std::vector<std::string>& pieces, double limit)
        {
            ScratchFolder scratch;
            const fs::path file = scratch.path / "source.mt";
            const auto bestOf = [&file](double best, const std::vector<std::string>& sources) {
                double ms = 0;
                for (const std::string& source : sources)
                {
                    std::ofstream(file) << source;
                    ms += compileMs(file);
                }
                return std::min(best, ms);
            };
            double largeMs = bestOf(1e9, {large});
            double piecesMs = bestOf(1e9, pieces);
            for (int run = 0; run < 4 && largeMs > limit * piecesMs; ++run)
            {
                largeMs = bestOf(largeMs, {large});
                piecesMs = bestOf(piecesMs, pieces);
            }
            if (largeMs > limit * piecesMs)
            {
                throw std::runtime_error(what + " took " + std::to_string(largeMs) + " ms, in pieces " +
                                         std::to_string(piecesMs) + " ms");
            }
        }
    }

    void ControlFlowTestSuite::addChainCompileTimeTests()
    {
        addOutputVerificationTest("MYT-667 Operand Types Along A Chain", passPath + "chainOperandTypes.mt");
        addMtcRoundTripTest("MYT-667 Operand Types Along A Chain (.mtc)", passPath + "chainOperandTypes.mt");
        addCallbackTest("MYT-667 A Long Chain Compiles In Linear Time", "",
                        [](auto&) { checkCostsLikePieces("a chain of 768 operands", chains(1, 768), {chains(16, 48)}, 4); });

        // MYT-742: calls in a chain, and functions in a file.
        addOutputVerificationTest("MYT-742 Long Chains Of Calls", passPath + "longCallChains.mt");
        addMtcRoundTripTest("MYT-742 Long Chains Of Calls (.mtc)", passPath + "longCallChains.mt");
        addOutputVerificationTest("MYT-742 String Switches Of Any Size", passPath + "largeStringSwitch.mt");
        addMtcRoundTripTest("MYT-742 String Switches Of Any Size (.mtc)", passPath + "largeStringSwitch.mt");
        addCallbackTest("MYT-742 A Long Stream Pipeline Compiles Like Short Ones", "",
                        [](auto&) { checkCostsLikePieces("a pipeline of 10 map()", pipelines(1, 10), {pipelines(5, 2)}, 4); });
        addCallbackTest("MYT-742 A File With Many Functions Compiles In Linear Time", "", [](auto&) {
            checkCostsLikePieces("a file with 4000 functions", functions(4000, "f"),
                                 std::vector<std::string>(4, functions(1000, "f")), 2.5);
        });
        addNullAnalysisCompileTimeTests();
    }

    // MYT-749: what is known about null is found once per expression. The first
    // took three times as long with each level: 15 seconds for these 12.
    void ControlFlowTestSuite::addNullAnalysisCompileTimeTests()
    {
        addCallbackTest("MYT-749 Nested Calls That Assign Their Arguments Compile In Linear Time", "", [](auto&) {
            checkCostsLikePieces("12 nested calls", assigningCalls(4, 12), {assigningCalls(16, 3)}, 4);
        });
        addCallbackTest("MYT-749 A Long Condition Compiles In Linear Time", "", [](auto&) {
            checkCostsLikePieces("a condition of 400 terms", conditions(1, 400), {conditions(16, 25)}, 4);
        });
        addCallbackTest("MYT-749 Nested Conditionals Compile In Linear Time", "", [](auto&) {
            checkCostsLikePieces("400 nested conditionals", conditionals(1, 400), {conditionals(16, 25)}, 4);
        });
        addCallbackTest("MYT-749 Many Variables Known To Hold A Value Compile In Linear Time", "", [](auto&) {
            checkCostsLikePieces("1600 variables", knownVariables(1, 1600), {knownVariables(16, 100)}, 3);
        });
        addCallbackTest("MYT-752 Nested Calls Of An Overloaded Method Compile Quickly", "", [](auto&) {
            checkCostsLikePieces("48 nested calls", overloadedCalls(4, 48), {overloadedCalls(32, 6)}, 10);
        });
    }
}
