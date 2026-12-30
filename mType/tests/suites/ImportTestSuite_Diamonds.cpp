#include "ImportTestSuite.hpp"

#include "../testFramework/TestTempDir.hpp"
#include "../../diagnostics/ExceptionConverter.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>

// Files that several imports reach: each is one file to every compiler pass.

namespace tests::testSuite
{
    namespace
    {
        namespace fs = std::filesystem;
        using Files = std::map<std::string, std::string>;

        fs::path writeProject(const std::string& name, const Files& files)
        {
            const fs::path folder = testFramework::TestTempDir::path() / ("imports_" + name);
            fs::create_directories(folder);
            for (const auto& [file, text] : files) std::ofstream(folder / file, std::ios::binary) << text;
            return folder / "main.mt";
        }

        void compile(const fs::path& source)
        {
            services::ScriptInterpreter compiler;
            compiler.compileToFile(source.string(), source.string() + "c");
        }

        void runScript(const fs::path& script)
        {
            services::ScriptInterpreter().runScript(script.string());
        }

        void checkInterfacesListedOnce()
        {
            const fs::path compiled = testFramework::TestTempDir::path() / "importDiamondInterface.mtc";
            services::ScriptInterpreter compiler;
            compiler.compileToFile("mType/tests/testFiles/import/pass/importDiamondInterface.mt", compiled.string());
            std::ifstream in(compiled, std::ios::binary);
            const auto program = vm::bytecode::BytecodeProgram::deserialize(in);
            std::set<std::string> names;
            for (const auto& declared : program.getInterfaces())
            {
                if (!names.insert(declared.name).second)
                    throw std::runtime_error("the .mtc lists interface " + declared.name + " more than once");
            }
            if (names.count("Named") == 0) throw std::runtime_error("the .mtc does not list interface Named");
        }

        // Something for every pass that looks at top-level declarations.
        std::string declarations(const std::string& name)
        {
            return "annotation Mark" + name + " { int value; }\n"
                   "interface Has" + name + " { function get(): int; }\n"
                   "@Mark" + name + "(value = " + name + "::ONE)\n"
                   "class " + name + " implements Has" + name + " {\n"
                   "    public static final int ONE = 1;\n"
                   "    public function get(): int { return 1; }\n}\n"
                   "function make" + name + "(): " + name + " { return new " + name + "(); }\n";
        }

        // Two files a layer. With `diamonds` both import both files of the next
        // layer (2^layers paths lead to the last one), else only the left one.
        Files layers(int count, bool diamonds)
        {
            Files files{{"main.mt", "import * from \"./L0.mt\";\nimport * from \"./R0.mt\";\n"}};
            for (int layer = 0; layer < count; ++layer)
            {
                const std::string next = std::to_string(layer + 1);
                const std::string imports = layer + 1 == count ? "" :
                    "import * from \"./L" + next + ".mt\";\nimport * from \"./R" + next + ".mt\";\n";
                const std::string left = "L" + std::to_string(layer), right = "R" + std::to_string(layer);
                files[left + ".mt"] = imports + declarations(left);
                files[right + ".mt"] = (diamonds ? imports : "") + declarations(right);
            }
            return files;
        }

        template <typename Work>
        double milliseconds(Work work)
        {
            const auto start = std::chrono::steady_clock::now();
            work();
            return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        }

        // The same files and declarations either way. The best of five
        // alternating runs: load slows both.
        template <typename Work>
        void checkDiamondsCostLikeATree(const std::string& what, Work work)
        {
            const fs::path tree = writeProject("tree", layers(16, false));
            const fs::path diamonds = writeProject("diamonds", layers(16, true));
            double treeMs = milliseconds([&] { work(tree); });
            double diamondMs = milliseconds([&] { work(diamonds); });
            for (int run = 0; run < 4 && diamondMs > 4 * treeMs; ++run)
            {
                treeMs = std::min(treeMs, milliseconds([&] { work(tree); }));
                diamondMs = std::min(diamondMs, milliseconds([&] { work(diamonds); }));
            }
            if (diamondMs > 4 * treeMs)
            {
                throw std::runtime_error(what + " 16 layers of import diamonds took " + std::to_string(diamondMs) +
                                         " ms, the same files imported once " + std::to_string(treeMs) + " ms");
            }
        }

        // The error of a program, with its file, line and column.
        template <typename Work>
        std::string errorOf(const fs::path& main, Work work)
        {
            try
            {
                work(main);
            }
            catch (const std::exception& e)
            {
                const auto diagnostic = diagnostics::fromException(e);
                const auto& at = diagnostic.primarySpan.start;
                return diagnostic.message + " at " + fs::path(at.getFilename()).filename().string() + ":" +
                       std::to_string(at.getLine()) + ":" + std::to_string(at.getColumn());
            }
            return "no error";
        }

        void checkErrorInFileReachedTwice(const std::string& bad, const std::string& expected)
        {
            Files files{{"bad.mt", bad},
                        {"left.mt", "import {X} from \"./bad.mt\";\nclass L { }\n"},
                        {"right.mt", "import {X} from \"./bad.mt\";\nclass R { }\n"}};
            for (const std::string imports : {"import {L} from \"./left.mt\";\n",
                                              "import {L} from \"./left.mt\";\nimport {R} from \"./right.mt\";\n"})
            {
                files["main.mt"] = imports;
                const fs::path main = writeProject("bad", files);
                for (const std::string& got : {errorOf(main, compile), errorOf(main, runScript)})
                {
                    if (got != expected) throw std::runtime_error("expected \"" + expected + "\", got \"" + got + "\"");
                }
            }
        }

        // A thousand files that each import the next one, `last` being the text
        // of the last. Files compiled inside one another overflowed the native
        // stack from about 900 on, and from about 130 when the last had an error.
        void checkImportChain(const std::string& last, const std::string& expected)
        {
            constexpr int LENGTH = 1200;
            Files files{{"last.mt", last}};
            for (int i = 0; i < LENGTH; ++i)
            {
                const std::string next = i + 1 == LENGTH ? "last" : "f" + std::to_string(i + 1);
                files["f" + std::to_string(i) + ".mt"] = "import * from \"./" + next + ".mt\";\n"
                    "class C" + std::to_string(i) + " { public function get(): int { return end(); } }\n";
            }
            const std::string chain = "import * from \"./f0.mt\";\n", end = "import * from \"./last.mt\";\n";
            // The last file is reached by the long way first, or by the short one.
            for (const std::string& imports : {chain + end, end + chain})
            {
                files["main.mt"] = imports + "int sum = end() + new C0().get();\n";
                const fs::path main = writeProject("chain", files);
                for (const std::string& got : {errorOf(main, compile), errorOf(main, runScript)})
                {
                    if (got != expected) throw std::runtime_error("expected \"" + expected + "\", got \"" + got + "\"");
                }
                files = {};
            }
        }
    }

    void ImportTestSuite::addDiamondTests()
    {
        addCallbackTest("MYT-667 A .mtc Lists Each Interface Once", "", [](auto&) { checkInterfacesListedOnce(); });
        addCallbackTest("MYT-667 Layers Of Import Diamonds Compile In Linear Time", "", [](auto&) {
            checkDiamondsCostLikeATree("compiling", compile);
        });
        addCallbackTest("MYT-667 Layers Of Import Diamonds Start In Linear Time", "", [](auto&) {
            checkDiamondsCostLikeATree("running", runScript);
        });
        const std::map<std::string, std::pair<std::string, std::string>> errors{
            {"Syntax", {"class X {\n    public function f(): int { return 1 }\n}\n",
                        "expected ';' at end of statement at bad.mt:2:41"}},
            {"Body", {"class X {\n    public function f(): int { return \"s\"; }\n}\n",
                      "Return type mismatch: expected int but got string at bad.mt:2:32"}},
            {"Parent", {"\nclass X extends Missing { }\n", "Parent class 'Missing' does not exist at bad.mt:2:7"}},
            {"Abstract Method", {"class X extends M { }\nabstract class M extends T { }\n"
                                 "abstract class T { public abstract function g(): void; }\n",
                                 "Concrete class 'X' must implement all abstract methods: g at bad.mt:1:7"}},
            {"Interface Method", {"interface I { function g(): int; }\nclass X implements I { }\n",
                                  "Class 'X' must implement method 'g' from interface 'I' at bad.mt:2:7"}},
            {"Annotation", {"class X { }\n@Nope\nfunction q(): int { return 1; }\n",
                            "Unknown annotation '@Nope' \xE2\x80\x94 no annotation type with this name has been declared."
                            " at bad.mt:2:2"}}};
        for (const auto& [kind, test] : errors)
        {
            const auto& [bad, expected] = test;
            addCallbackTest("MYT-667 Error In A File Two Imports Reach: " + kind, "",
                            [bad = bad, expected = expected](auto&) { checkErrorInFileReachedTwice(bad, expected); });
        }

        addCallbackTest("MYT-742 A Chain Of 1200 Imports", "", [](auto&) {
            checkImportChain("function end(): int { return 1; }\n", "no error");
        });
        addCallbackTest("MYT-742 A Syntax Error 1200 Imports Deep", "", [](auto&) {
            checkImportChain("function end(): int { return 1 }\n", "expected ';' at end of statement at last.mt:1:32");
        });
        addCallbackTest("MYT-742 A Type Error 1200 Imports Deep", "", [](auto&) {
            checkImportChain("function end(): int { return \"s\"; }\n",
                             "Return type mismatch: expected int but got string at last.mt:1:23");
        });
    }
}
