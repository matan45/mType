// MYT-735 — variables read before they are assigned, registered into
// DiagnosticsHandlerTestSuite.

#include "DiagnosticsHandlerTestSuite.hpp"

#include "TestFixtures.hpp"
#include "../src/utils/LspDiagnosticConverter.hpp"

#include <string>

namespace mtype::lsp::test {

namespace {

// The messages the document's diagnostics carry, one a line, with 1-based lines.
std::string diagnosticsOf(const std::string& source) {
    auto docMgr = makeDocManager("file:///assigned.mt", source);
    std::string text;
    for (const auto& d : docMgr->getDocument("file:///assigned.mt")->diagnostics) {
        const auto lsp = toLspDiagnostic(d, "file:///assigned.mt");
        text += std::to_string(lsp.range.start.line + 1) + ": " + lsp.message + "\n";
    }
    return text;
}

} // namespace

void registerMyt735DiagnosticsTests(LspTestHarness& harness) {

    harness.addTest("MYT-735 each variable read before it is assigned is reported once", []() {
        const std::string text = diagnosticsOf(
            "class Apple { public int grams; }\n"
            "function f(bool c): int {\n"
            "    Apple a;\n"
            "    if (c) { a = new Apple(); }\n"
            "    print(a == null);\n"
            "    return a.grams;\n"
            "}\n"
            "int[] row;\n"
            "print(row.length);\n");
        const std::string first = "Variable 'a' of type 'Apple' is read before it is assigned";
        require(text.find("5: " + first) != std::string::npos, "local not reported: " + text);
        require(text.find(first) == text.rfind(first), "reported twice: " + text);
        require(text.find("9: Variable 'row' of type 'int[]' is read before it is assigned") != std::string::npos,
                "global not reported: " + text);
    });

    harness.addTest("MYT-735 assigned, nullable and primitive variables are silent", []() {
        const std::string text = diagnosticsOf(
            "class Apple { public int grams; }\n"
            "function f(bool c): int {\n"
            "    Apple a;\n"
            "    if (c) { a = new Apple(); } else { return 0; }\n"
            "    return a.grams;\n"
            "}\n"
            "Apple? maybe;\n"
            "int n;\n"
            "print(n + (maybe == null ? 1 : 2));\n"
            "Apple shared;\n"
            "function init(): void { shared = new Apple(); }\n"
            "init();\n"
            "print(shared.grams);\n");
        require(text.find("before it is assigned") == std::string::npos, "unexpected: " + text);
    });

    harness.addTest("MYT-735 assignments are not checked while an import is unresolved", []() {
        const std::string text = diagnosticsOf(
            "import { Nope } from \"./Nope.mt\";\nint[] row;\nprint(row.length);\n");
        require(text.find("before it is assigned") == std::string::npos, "unexpected: " + text);
    });

    harness.addTest("A variable that another case of the switch declares is reported", []() {
        const std::string text = diagnosticsOf(
            "function f(int x): int {\n"
            "    switch (x) {\n"
            "        case 1: int n = 2; return n;\n"
            "        case 2: n = 3; return n;\n"
            "        case 3: return n;\n"
            "    }\n"
            "    return 0;\n"
            "}\n");
        const std::string message = "Variable 'n' of type 'int' is read before it is assigned: "
                                    "another case of the switch declares it";
        require(text.find("5: " + message) == 0, "expected line 5 only: " + text);
        require(text.find(message) == text.rfind(message), "reported twice: " + text);
    });

    harness.addTest("Nested interpolation and a lambda in a conditional parse", []() {
        const std::string text = diagnosticsOf(
            "interface Op { function apply(int a): int; }\n"
            "int n = 1;\n"
            "print($\"a {$\"b {n} c\"} d {n}\");\n"
            "Op op = n > 0 ? a -> a + 1 : (a) -> a;\n"
            "print(op.apply(1));\n");
        require(text.empty(), "unexpected: " + text);
    });
}

} // namespace mtype::lsp::test
