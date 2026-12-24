// Case labels with one value and a second `default`, registered into
// DiagnosticsHandlerTestSuite.

#include "DiagnosticsHandlerTestSuite.hpp"

#include "TestFixtures.hpp"
#include "../src/utils/LspDiagnosticConverter.hpp"

#include <string>

namespace mtype::lsp::test {

namespace {

// The messages the document's diagnostics carry, one a line, with the
// 1-based position in front.
std::string diagnosticsOf(const std::string& source) {
    auto docMgr = makeDocManager("file:///cases.mt", source);
    std::string text;
    for (const auto& d : docMgr->getDocument("file:///cases.mt")->diagnostics) {
        const auto lsp = toLspDiagnostic(d, "file:///cases.mt");
        text += std::to_string(lsp.range.start.line + 1) + ":" + std::to_string(lsp.range.start.character + 1) +
                " " + lsp.message + "\n";
    }
    return text;
}

void requireReported(const std::string& text, const std::string& diagnostic) {
    require(text.find(diagnostic) != std::string::npos, "missing '" + diagnostic + "' in: " + text);
}

} // namespace

void registerDuplicateCaseDiagnosticsTests(LspTestHarness& harness) {

    harness.addTest("Every duplicate case label and default of a document is reported", []() {
        const std::string text = diagnosticsOf(
            "class Holder {\n"
            "    public function f(int x): void {\n"
            "        switch (x) {\n"
            "            case -1: print(1); break;\n"
            "            case 2: print(2); break;\n"
            "            case -1: print(3); break;\n"
            "            case 2.0: print(4); break;\n"
            "            default: print(5); break;\n"
            "            default: print(6); break;\n"
            "        }\n"
            "    }\n"
            "}\n"
            "match (\"a\") {\n"
            "    case null -> print(1);\n"
            "    case \"a\" -> { switch (true) { case true: case true: print(2); } }\n"
            "    case null -> print(3);\n"
            "    case \"a\" -> print(4);\n"
            "}\n");
        requireReported(text, "6:18 Duplicate case label: the case on line 4, column 18 has the same value");
        requireReported(text, "7:18 Duplicate case label: the case on line 5, column 18 has the same value");
        requireReported(text, "9:13 Duplicate 'default': the first one is on line 8, column 13");
        requireReported(text, "15:51 Duplicate case label: the case on line 15, column 40 has the same value");
        requireReported(text, "16:5 Duplicate case label: the case on line 14, column 5 has the same value");
        requireReported(text, "17:10 Duplicate case label: the case on line 15, column 10 has the same value");
    });

    harness.addTest("Duplicate case labels are reported while an import is unresolved", []() {
        const std::string text = diagnosticsOf(
            "import { Nope } from \"./Nope.mt\";\nswitch (1) { case 1: break; case 1: break; }\n");
        requireReported(text, "2:34 Duplicate case label: the case on line 2, column 19 has the same value");
    });

    harness.addTest("Distinct labels and labels with an unknown value are silent", []() {
        const std::string text = diagnosticsOf(
            "class Level { public static final int LOW = 1; public static final int MIN = 1; }\n"
            "final int one = 1;\n"
            "switch (1) {\n"
            "    case Level::LOW: break;\n"
            "    case Level::MIN: break;\n"
            "    case one: break;\n"
            "    case 1: match (1) { case 1 -> print(1); default -> print(2); } break;\n"
            "    case -1: break;\n"
            "    default: break;\n"
            "}\n");
        require(text.find("Duplicate") == std::string::npos, "unexpected: " + text);
    });
}

} // namespace mtype::lsp::test
