// MYT-756 — utils::tokenText reads a token's text through the line starts the
// document keeps with its tokens. Both must come from the same parse.

#include "DocumentManagerTestSuite.hpp"

#include "../src/DocumentManager.hpp"
#include "../src/utils/LSPUtils.hpp"
#include "../src/utils/TokenOffsets.hpp"
#include "../../mType/token/TokenType.hpp"
#include "TestFixtures.hpp"

#include <string>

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

} // namespace

void registerMyt756DocumentManagerTests(LspTestHarness& harness) {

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
