// MYT-756 — operands an operator does not take and case labels that can never
// match (OperandAnalyzer), with the compiler's texts. Registered into
// DiagnosticsHandlerTestSuite.

#include "DiagnosticsHandlerTestSuite.hpp"

#include "RepoRoot.hpp"
#include "TestFixtures.hpp"
#include "../src/utils/LspDiagnosticConverter.hpp"
#include "../src/utils/UriUtils.hpp"
#include "../../mType/services/FileReader.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

namespace fs = std::filesystem;

const std::string BOXES = "import * from \"Int.mt\"; import * from \"Float.mt\"; "
                          "import * from \"Bool.mt\"; import * from \"String.mt\";\n";
const std::string CAST_HINT = " may or may not be a number: cast it, as in '(Int) x'";
const std::string JOIN_HINT = ", or join texts, as in '\"\" + x'";

fs::path testFiles() {
    const auto root = findRepoRoot();
    require(root.has_value(), "cannot find mType/tests/testFiles/lib above the working directory");
    return *root / "mType" / "tests" / "testFiles";
}

std::string errorsOf(const std::string& source, const fs::path& file) {
    const std::string uri = UriUtils::filePathToUri(file.string());
    auto docMgr = makeDocManager(uri, source);
    std::string text;
    for (const auto& d : docMgr->getDocument(uri)->diagnostics) {
        const auto lsp = toLspDiagnostic(d, uri);
        if (lsp.severity != 1) continue;
        text += std::to_string(lsp.range.start.line + 1) + ":" + std::to_string(lsp.range.start.character + 1) +
                ": " + lsp.message + "\n";
    }
    return text;
}

// The document lies beside Int.mt, Float.mt, Bool.mt and String.mt.
void requireErrors(const std::string& source, const std::string& expected) {
    const std::string errors = errorsOf(source, testFiles() / "lib" / "primitives" / "__operands__.mt");
    require(errors == expected, "expected:\n" + expected + "got:\n" + errors);
}

bool isOperandError(const std::string& message) {
    for (const char* start : {"Invalid operation: cannot apply", "Cannot apply '", "The operand of '", "An operand of '",
                              "Switch case value of type", "Match case value of type"}) {
        if (message.rfind(start, 0) == 0) return true;
    }
    return false;
}

// Files of `folder` that compile, and what the server says against them.
std::string operandErrorsBelow(const fs::path& folder, std::size_t& files) {
    std::string found;
    DocumentManager docMgr;
    for (const auto& entry : fs::recursive_directory_iterator(folder)) {
        if (entry.path().extension() != ".mt") continue;
        ++files;
        lexer::FileReader reader;
        const std::string uri = UriUtils::filePathToUri(entry.path().string());
        docMgr.openDocument(uri, reader.readFile(entry.path().string()), 1);
        for (const auto& d : docMgr.getDocument(uri)->diagnostics) {
            if (isOperandError(d.message)) {
                found += entry.path().filename().string() + ":" + std::to_string(d.primarySpan.start.getLine()) + " " +
                         d.message + "\n";
            }
        }
        docMgr.closeDocument(uri);
    }
    return found;
}

void registerOperandTests(LspTestHarness& harness) {

    harness.addTest("MYT-756 operands an operator does not take are reported", []() {
        requireErrors(BOXES +
            "Object o = new Int(1);\n"
            "print(o + 1);\n"
            "print(o - 1);\n"
            "print(true < false);\n"
            "print(new Int(1) == new String(\"1\"));\n"
            "print(new Bool(true) + 1);\n"
            "print(5.5 & 1);\n"
            "int[] row = [1];\n"
            "print(row * 2);\n",
            "3:9: Invalid operation: cannot apply '+' to Object and int. Object" + CAST_HINT + JOIN_HINT + "\n"
            "4:9: Invalid operation: cannot apply '-' to Object and int. Object" + CAST_HINT + "\n"
            "5:12: Invalid operation: cannot apply '<' to bool and bool\n"
            "6:18: Invalid operation: cannot apply '==' to Int and String\n"
            "7:22: Invalid operation: cannot apply '+' to Bool and int\n"
            "8:11: Invalid operation: cannot apply '&' to float and int\n"
            "10:11: Invalid operation: cannot apply '*' to int[] and int\n");
    });

    harness.addTest("MYT-756 the operand of a unary or logical operator is reported at the operand", []() {
        requireErrors(BOXES +
            "class Door { }\n"
            "Door door = new Door();\n"
            "print(+true);\n"
            "print(~5.5);\n"
            "print(-door);\n"
            "print(!door);\n"
            "print(true && door);\n"
            "print(1 || true);\n",
            "4:8: The operand of '+' must be a number, not bool\n"
            "5:8: The operand of '~' must be an int, not float\n"
            "6:8: The operand of '-' must be a number, not Door\n"
            "7:8: The operand of '!' must be a bool, not Door. Use '!= null' to ask whether it is null.\n"
            "8:15: An operand of '&&' must be a bool, not Door. Use '!= null' to ask whether it is null.\n"
            "9:9: Invalid operation: cannot apply '||' to int and bool\n");
    });

    harness.addTest("MYT-756 operands an operator takes are silent", []() {
        requireErrors(BOXES +
            "class Door { }\n"
            "Object o = new Int(1);\n"
            "Door door = new Door();\n"
            "print(\"\" + o + (o + \"a\") + (door + 1) + (door + o) + ((Int) o + 1) + (o == new Int(1)));\n"
            "print(new Int(1) + 2 * new Float(1.5) % 2 - -new Int(3));\n"
            "print(+new Int(1) < 2 && !new Bool(false) || (new Int(6) & 3) == ~1);\n"
            "print(new Int(1) == new Float(1.0));\n"
            "print(door == null);\n",
            "");
    });

    harness.addTest("MYT-756 a type parameter counts as its bound", []() {
        requireErrors(BOXES +
            "function <T> plain(T a): string { return \"\" + (a + 1); }\n"
            "function <T extends Int> bound(T a, T b): int { return a + b; }\n"
            "class Sum<T, U extends Float> {\n"
            "    private T one; private U two;\n"
            "    public constructor(T one, U two) { this.one = one; this.two = two; }\n"
            "    public function wrong(): bool { return this.one < this.one; }\n"
            "    public function right(): bool { return this.two < 1; }\n"
            "}\n",
            "2:50: Invalid operation: cannot apply '+' to T and int. T" + CAST_HINT + JOIN_HINT + "\n"
            "7:53: Invalid operation: cannot apply '<' to T and T. T" + CAST_HINT + "\n");
    });

    harness.addTest("MYT-756 what is made of a wrong operand is not reported again", []() {
        requireErrors(BOXES +
            "Object o = new Int(1);\n"
            "print(-((o * 1) - 2) < 3);\n",
            "3:12: Invalid operation: cannot apply '*' to Object and int. Object" + CAST_HINT + "\n");
    });

    harness.addTest("MYT-756 a compound assignment is judged as its operator, once", []() {
        requireErrors(BOXES +
            "class Cell { public bool b; public static bool s; }\n"
            "Cell c = new Cell();\n"
            "bool[] flags = [true];\n"
            "int i = 1;\n"
            "flags[i - 1] += true;\n"
            "c.b += true;\n"
            "Cell::s -= true;\n"
            "i += true;\n"
            "i += 1;\n",
            "6:14: Invalid operation: cannot apply '+' to bool and bool\n"
            "7:5: Invalid operation: cannot apply '+' to bool and bool\n"
            "8:9: Invalid operation: cannot apply '-' to bool and bool\n"
            "9:1: Invalid operation: cannot apply '+' to int and bool\n");
    });
}

void registerNullableOperandTests(LspTestHarness& harness) {

    const std::string mayBeNull = " to a nullable operand. Add a null check (if (x != null) { ... }) or change the "
                                  "operand's declared type to non-nullable.\n";

    harness.addTest("MYT-756 a nullable operand that nothing checks is reported", [mayBeNull]() {
        requireErrors(BOXES +
            "class Cell { public Int? n; }\n"
            "function add(Int? n): int { return n + 1; }\n"
            "function less(Cell c): bool { return 2 < c.n; }\n"
            "function not(Bool? b): bool { return !b; }\n"
            "function more(Int? n): void { n += 1; }\n"
            "function join(String? s): string { return s + \"b\"; }\n",
            "3:36: Cannot apply '+'" + mayBeNull +
            "4:44: Cannot apply '<'" + mayBeNull +
            "5:39: Cannot apply '!'" + mayBeNull +
            "6:31: Cannot apply '+'" + mayBeNull +
            "7:43: Cannot apply '+'" + mayBeNull);
    });

    harness.addTest("MYT-756 a nullable operand that may have been checked is silent", []() {
        requireErrors(BOXES +
            "class Cell { public Int? n; }\n"
            "function add(Int? n): int { if (n == null) { return 0; } return n + 1; }\n"
            "function less(Cell c): bool { return c.n != null && 2 < c.n; }\n"
            "function type(Object? o): int { return o isClassOf Int ? 1 : 0; }\n"
            "function store(Int? n): int { n = new Int(1); return n + 1; }\n"
            "function join(String? s): string { return \"a\" + s; }\n"
            "function same(Int? n): bool { return n == 1 || 1 != n; }\n",
            "");
    });
}

void registerCaseLabelTests(LspTestHarness& harness) {

    harness.addTest("MYT-756 a case label that can never match is reported", []() {
        requireErrors(BOXES +
            "int n = 1;\n"
            "switch (n) { case 1: break; case \"a\": break; default: break; }\n"
            "match (n) { case 2 -> { print(\"two\"); } case true -> { print(\"yes\"); } }\n",
            "3:34: Switch case value of type string cannot match a switch on int\n"
            "4:46: Match case value of type bool cannot match a match on int\n");
    });
}

void registerUncertainOperandTests(LspTestHarness& harness) {

    // Two aliases of a class are one class, reported by its name.
    harness.addTest("MYT-756 an import alias is the class it stands for", []() {
        requireErrors(
            "import { Int as Number, Int as Count } from \"Int.mt\"; import { String as Text } from \"String.mt\";\n"
            "Number a = new Number(1); Count b = new Count(2);\n"
            "print(a == b); print(a + b); print(new Text(\"t\") + a);\n"
            "print(a < new Text(\"t\"));\n",
            "4:9: Invalid operation: cannot apply '<' to Int and String\n");
    });

    harness.addTest("MYT-756 operands whose type is not certain are silent", []() {
        requireErrors(BOXES +
            "function pick(int n): Object { return new Int(n); }\n"
            "function pick(string s): int { return 1; }\n"
            "class Bag { public function get(int i): Object { return new Int(i); }\n"
            "            public function get(string s): int { return 1; } }\n"
            "print(pick(\"a\") + 1);\n"
            "print(new Bag().get(\"a\") + 1);\n"
            "print((1 < 2 ? 1 : 2) + 1);\n",
            "");
    });

    // The variable is its own initializer: this ran out of stack.
    harness.addTest("MYT-756 a variable that is never declared does not end the server", []() {
        errorsOf("function f(): void { x = 1 + x; y = z + 1; z = y + 1; x = x * 2; }\n",
                 testFiles() / "lib" / "primitives" / "__operands__.mt");
    });

    harness.addTest("MYT-756 a chain of untyped variables is judged in linear time", []() {
        std::string source = "function f(): int {\n    v0 = 1;\n";
        for (int i = 1; i <= 60; ++i) {
            source += "    v" + std::to_string(i) + " = v" + std::to_string(i - 1) + " * v" + std::to_string(i - 1) + ";\n";
        }
        requireErrors(source + "    v60 = v60 + 1;\n    return 1 & 1.5;\n}\n",
                      "64:14: Invalid operation: cannot apply '&' to int and float\n");
    });
}

} // namespace

void registerMyt756DiagnosticsTests(LspTestHarness& harness) {
    registerOperandTests(harness);
    registerNullableOperandTests(harness);
    registerCaseLabelTests(harness);
    registerUncertainOperandTests(harness);

    harness.addTest("MYT-756 no operand of a program that compiles is reported", []() {
        std::size_t files = 0;
        std::string found;
        for (const char* folder : {"typeChecking/pass", "nullSafety/pass", "numerics/pass", "import/pass/alias"}) {
            found += operandErrorsBelow(testFiles() / folder, files);
        }
        require(files > 200, "expected at least 200 files, found " + std::to_string(files));
        require(found.empty(), found);
    });
}

} // namespace mtype::lsp::test
