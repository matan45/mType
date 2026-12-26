// MYT-756 — utils::tokenText reads a token's text through the line starts the
// document keeps with its tokens. Both must come from the same parse. And which
// documents an edit in a file they import makes stale.

#include "DocumentManagerTestSuite.hpp"

#include "../src/DocumentManager.hpp"
#include "../src/utils/LSPUtils.hpp"
#include "../src/utils/TokenOffsets.hpp"
#include "../../mType/token/TokenType.hpp"
#include "NavigationFixture.hpp"
#include "TestFixtures.hpp"

#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

const std::string kUri = "file:///test/token_text.mt";

// The document's identifiers in order, each followed by a space.
std::string identifiers(const Document& doc) {
    std::string out;
    for (const auto& tok : doc.tokens) {
        if (tok.type == token::TokenType::IDENTIFIER) out += utils::tokenText(&doc, tok) + " ";
    }
    return out;
}

void requireIdentifiers(const Document& doc, const std::string& expected, const std::string& label) {
    const std::string got = identifiers(doc);
    require(got == expected, label + ": expected '" + expected + "', got '" + got + "'");
}

// The stale documents by file name, brought up to date on the way.
std::vector<std::string> staleImporters(DocumentManager& docMgr) {
    std::vector<std::string> names;
    while (const auto uri = docMgr.staleImporter()) {
        names.push_back(uri->substr(uri->rfind('/') + 1));
        docMgr.parseDocument(*uri);
    }
    return names;
}

void registerImporterTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 an edit makes the documents stale that import the file", []() {
        NavigationFixture f;
        const std::string text = "function give(): int { return 1; }\n";
        f.write("a.mt", text);
        f.write("direct.mt", "import { give } from \"./a.mt\";\nint d = give();\n");
        f.write("middle.mt", "import { give } from \"./a.mt\";\n");
        f.write("indirect.mt", "import * from \"./middle.mt\";\nint i = give();\n");
        f.write("other.mt", "int o = 1;\n");
        for (const std::string name : {"direct.mt", "indirect.mt", "other.mt"}) f.open(name);
        f.docMgr.openDiskSnapshot(f.uriOf("middle.mt"), f.files.at("middle.mt"));  // not in the editor

        const std::string a = f.uriOf("a.mt");
        f.docMgr.openDocument(a, text, 1);
        require(!f.docMgr.staleImporter(), "opened with the text on disk");
        f.docMgr.updateDocument(a, "function give(): int { return 1; }\r\n", 2);
        require(!f.docMgr.staleImporter(), "only the line ends changed");
        f.docMgr.updateDocument(a, "function give(): str", 3);
        f.docMgr.updateDocument(a, "function give(): string { return \"s\"; }\n", 4);
        requireSameSet(staleImporters(f.docMgr), {"direct.mt", "indirect.mt"}, "stale after the edits");
        f.docMgr.updateDocument(a, "function give(", 5);
        requireSameSet(staleImporters(f.docMgr), {"direct.mt", "indirect.mt"}, "stale while the file is broken");
        f.docMgr.updateDocument(a, text, 6);
        requireSameSet(staleImporters(f.docMgr), {"direct.mt", "indirect.mt"}, "stale when it is right again");
    });

    harness.addTest("MYT-756 two files that import each other make each other stale, not themselves", []() {
        NavigationFixture f;
        f.write("a.mt", "import * from \"./b.mt\";\nclass A {}\n");
        f.write("b.mt", "import * from \"./a.mt\";\nclass B {}\n");
        const std::string a = f.open("a.mt");
        f.open("b.mt");
        f.docMgr.updateDocument(a, f.files.at("a.mt") + "class A2 {}\n", 2);
        requireSameSet(staleImporters(f.docMgr), {"b.mt"}, "stale after an edit in a.mt");
    });
}

} // namespace

void registerMyt756DocumentManagerTests(LspTestHarness& harness) {
    registerImporterTests(harness);

    harness.addTest("MYT-756 token texts follow an edit that moves every line", []() {
        auto docMgr = makeDocManager(kUri, "int first = 1;\nint second = first;\n");
        requireIdentifiers(*docMgr->getDocument(kUri), "first second first ", "as opened");

        docMgr->updateDocument(kUri, "// a new first line\n\nint first = 1;\nint other = first;\n", 2);
        requireIdentifiers(*docMgr->getDocument(kUri), "first other first ", "after the edit");
    });

    harness.addTest("MYT-756 token texts of a file with CRLF line ends", []() {
        auto docMgr = makeDocManager(kUri, "int first = 1;\r\n\r\nint second = first;\r\n");
        requireIdentifiers(*docMgr->getDocument(kUri), "first second first ", "CRLF");
    });

    harness.addTest("MYT-756 token texts before a lexer error", []() {
        auto docMgr = makeDocManager(kUri, "int first = 1;\n");
        docMgr->updateDocument(kUri, "int moved = 1;\nint second = moved;\n'\nint third = 3;\n", 2);
        const Document& doc = *docMgr->getDocument(kUri);
        require(!doc.tokensCoverContent(), "the stray ' stops the lexer");
        requireIdentifiers(doc, "moved second moved ", "the tokens before the error");
    });

    harness.addTest("MYT-756 an offset and its position agree on every line", []() {
        const std::string text = "ab\n\ncd\r\nlast";
        const utils::TokenOffsets offsets(text);
        const auto requireAt = [&](std::size_t offset, int line, int character) {
            const Position at = offsets.positionOf(offset);
            require(at.line == line && at.character == character, "offset " + std::to_string(offset)
                + " is at " + std::to_string(at.line) + ":" + std::to_string(at.character));
        };
        requireAt(0, 0, 0);
        requireAt(2, 0, 2);   // the line break belongs to its line
        requireAt(3, 1, 0);   // an empty line
        requireAt(4, 2, 0);
        requireAt(8, 3, 0);
        requireAt(12, 3, 4);  // the end of the text
        requireAt(99, 3, 4);  // behind it
    });
}

} // namespace mtype::lsp::test
