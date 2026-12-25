#include "DiagnosticsTestSuite.hpp"

#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "../testFramework/CommandLineProject.hpp"
#include "../testFramework/TestTempDir.hpp"
#include "../../analysis/UnusedVariableAnalyzer.hpp"
#include "../../ast/ASTNode.hpp"
#include "../../lexer/Lexer.hpp"
#include "../../parser/Parser.hpp"
#include "../../services/ImportManager.hpp"

// MYT-748: where an unused variable is reported, and where it is not.
namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        struct Case
        {
            std::string what;
            std::string source;
            // The variables reported, each followed by its line and a space.
            std::string reported;
        };

        const std::vector<Case> kReported = {
            {"top level", "int a = 1;\nprint(2);\n", "a:1 "},
            {"function", "function f(): int {\n    int a = 1;\n    return 2;\n}\n", "a:2 "},
            {"block in a function", "function f(): void {\n    if (true) {\n        int a = 1;\n    }\n}\n", "a:3 "},
            {"method, constructor and static method",
             "class A {\n    public constructor() { int a = 1; }\n    public function f(): void { int b = 1; }\n"
             "    public static function g(): void { int c = 1; }\n}\n", "a:2 b:3 c:4 "},
            {"lambda body", "interface F { function f(): void; }\nF f = () -> {\n    int a = 1;\n};\nf.f();\n", "a:3 "},
            {"lambda in a field initializer",
             "interface F { function f(): void; }\nclass A {\n    F f = () -> { int a = 1; };\n}\n", "a:3 "},
            {"case and default of a switch",
             "switch (1) {\n    case 1: int a = 1; break;\n    default: int b = 1; break;\n}\n", "a:2 b:3 "},
            {"arm of a match", "match (1) {\n    case 1 -> { int a = 1; }\n    default -> { int b = 1; }\n}\n", "a:2 b:3 "},
            {"try, catch and finally",
             "try {\n    int a = 1;\n} catch (Object e) {\n    int b = 1;\n} finally {\n    int c = 1;\n}\n", "a:2 b:4 c:6 "},
            {"bodies of loops",
             "for (int i = 0; i < 2; i++) { int a = i; }\nwhile (false) { int b = 1; }\ndo { int c = 1; } while (false);\n",
             "a:1 b:2 c:3 "},
            {"loop variable of a for", "for (int i = 0; ; ) { break; }\n", "i:1 "},
            {"after an import", "import * from \"Other.mt\";\nif (true) {\n    int a = 1;\n}\n", "a:3 "},
            {"next to a member and an element store",
             "class A { public int n = 0; }\nfunction f(A a, int[] b): void {\n    int c = 1;\n    a.n = 2;\n    b[0] = 3;\n}\n",
             "c:3 "},
            {"hidden by a parameter",
             "interface F { function f(int n): int; }\nint a = 1;\nF f = a -> a + 1;\nprint(f.f(1));\n", "a:2 "},
            {"hidden in a block", "int a = 1;\nif (true) {\n    int a = 2;\n    print(a);\n}\n", "a:1 "},
        };

        const std::vector<Case> kNotReported = {
            {"parameters",
             "class A {\n    public constructor(int a) { }\n    public function f(int b): void { }\n}\n"
             "function g(int c): void { }\nprint(1);\n", ""},
            {"parameter of a lambda", "interface F { function f(int n): int; }\nF f = n -> 1;\nprint(f.f(1));\n", ""},
            {"names of catch, for-each and match",
             "try { print(1); } catch (Object e) { }\nint[] all = [1];\nfor (int one : all) { }\n"
             "Object? o = null;\nmatch (o) { case Object some -> print(1); default -> print(2); }\n", ""},
            {"a name with an underscore", "function f(): void { int _a = 1; }\n", ""},
            {"read in a lambda",
             "interface F { function f(): int; }\nfunction f(): F {\n    int a = 1;\n    return () -> a;\n}\n", ""},
            {"read by a function above it", "function f(): int { return a; }\nint a = 1;\nprint(f());\n", ""},
            {"read by a method above it",
             "class A { public function f(): int { return a; } }\nint a = 1;\nprint(new A().f());\n", ""},
            {"stored into after the declaration", "function f(): void {\n    int a = 1;\n    a = 2;\n    a++;\n}\n", ""},
            {"called as a lambda", "interface F { function f(int n): int; }\nF f = n -> n;\nprint(f(1));\n", ""},
            {"read in an interpolated string", "function f(): string {\n    int a = 1;\n    return $\"{a}\";\n}\n", ""},
            {"a file that only declares", "int LIMIT = 5;\nfinal string NAME = \"n\";\nfunction f(): int { return 1; }\n", ""},
            {"a store without a type", "import * from \"Other.mt\";\ncounter = 5;\nprint(1);\n", ""},
        };

        std::string reportedIn(const std::string& source)
        {
            const std::string file = (TestTempDir::path() / "unused_variables.mt").string();
            std::ofstream(file, std::ios::binary) << source;
            lexer::Lexer lexer(file);
            const auto program = parser::Parser(lexer, nullptr).parseProgram();
            std::string reported;
            for (const auto& warning : analysis::UnusedVariableAnalyzer::analyze(program.get()))
            {
                const size_t name = warning.message.find('\'') + 1;
                reported += warning.message.substr(name, warning.message.rfind('\'') - name) + ":" +
                    std::to_string(warning.primarySpan.start.getLine()) + " ";
            }
            return reported;
        }

        // A variable of one file of a project may be read in another one.
        void checkVariableOfAnotherFile()
        {
            const CommandLineProject project("shared_variable", {
                {"app.mtproj", "<Project Name=\"app\" Version=\"1.0.0\">\n<Source><Include>src/*.mt</Include></Source>\n"
                               "<Output Directory=\"build\" />\n</Project>\n"},
                {"src/Limits.mt", "int LIMIT = 5;\nfunction twice(int n): int { int spare = 1; return n * 2; }\n"},
                {"src/Main.mt", "import * from \"./Limits.mt\";\nprint(twice(LIMIT));\n"}});
            const std::string output = project.mType("--build", "app.mtproj");
            requireText(output, "unused variable 'spare'", "mType --build");
            requireNoText(output, "LIMIT", "mType --build");
        }
    }

    void DiagnosticsTestSuite::addUnusedVariableTests()
    {
        for (const auto* cases : {&kReported, &kNotReported})
        {
            const std::string kind = cases == &kReported ? "MYT-748 unused variable: " : "MYT-748 no unused variable: ";
            for (const Case& one : *cases)
            {
                addCallbackTest(kind + one.what, "", [one](services::ScriptAPI&) {
                    const std::string reported = reportedIn(one.source);
                    if (reported != one.reported)
                    {
                        throw std::runtime_error("expected \"" + one.reported + "\", got \"" + reported + "\"");
                    }
                });
            }
        }
        addCallbackTest("MYT-748 no unused variable: read in another file of the project", "",
                        [](services::ScriptAPI&) { checkVariableOfAnotherFile(); });
    }
}
