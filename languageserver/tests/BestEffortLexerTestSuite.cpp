#include "BestEffortLexerTestSuite.hpp"

#include "../src/DocumentManager.hpp"
#include "../src/analysis/BestEffortLexer.hpp"
#include "../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../mType/errors/ParseException.hpp"
#include "../../mType/token/TokenType.hpp"
#include "TestFixtures.hpp"

#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

::diagnostics::Diagnostic parseError(const std::string& message, int line, int column) {
    return ::diagnostics::fromException(
        errors::ParseException(message, errors::SourceLocation("file:///b.mt", line, column)));
}

} // namespace

void BestEffortLexerTestSuite::registerTests(LspTestHarness& harness) {

    harness.addTest("MYT-535 lexBestEffort lexes a clean text through END", []() {
        auto lexed = analysis::lexBestEffort("file:///clean.mt", "int a = 1;\n");
        require(!lexed.error.has_value(), "a clean text has no lexer error");
        require(lexed.tokens.size() == 6, "int a = 1 ; END: got " + std::to_string(lexed.tokens.size()));
        require(lexed.tokens.back().type == token::TokenType::END, "the last token is END");
    });

    harness.addTest("MYT-535 lexBestEffort keeps the tokens before a lexer error", []() {
        auto lexed = analysis::lexBestEffort("file:///stray.mt", "int a = 1;\n)\nint b = 2;\n");
        require(lexed.error.has_value(), "a stray ) is a lexer error");
        require(lexed.error->message == "Unmatched closing parenthesis",
            "unexpected message: " + lexed.error->message);
        require(lexed.error->primarySpan.start.getLine() == 2
                && lexed.error->primarySpan.start.getColumn() == 1,
            "the error is at the ) (2:1)");
        require(lexed.tokens.size() == 5, "int a = 1 ; before the ): got " + std::to_string(lexed.tokens.size()));
        require(lexed.tokens.back().type != token::TokenType::END, "a partial list has no END");
    });

    harness.addTest("MYT-535 appendUnlessReported drops only the same report", []() {
        std::vector<::diagnostics::Diagnostic> diagnostics;
        analysis::appendUnlessReported(diagnostics, parseError("Unmatched closing brace", 3, 1));
        analysis::appendUnlessReported(diagnostics, parseError("Unmatched closing brace", 3, 1));
        require(diagnostics.size() == 1, "the same report twice is kept once");
        analysis::appendUnlessReported(diagnostics, parseError("Unmatched closing brace", 7, 1));
        require(diagnostics.size() == 2, "the same message at another line is another report");
        analysis::appendUnlessReported(diagnostics, parseError("Unmatched closing parenthesis", 3, 1));
        require(diagnostics.size() == 3, "another message at the same place is another report");
    });

    harness.addTest("MYT-535 tokensCoverContent tells a full lex from a partial one", []() {
        const std::string uri = "file:///covers.mt";
        auto docMgr = makeDocManager(uri, "class A {}\n");
        require(docMgr->getDocument(uri)->tokensCoverContent(), "a clean document lexes to the end");
        docMgr->updateDocument(uri, "class A {}\n)\n", 2);
        require(!docMgr->getDocument(uri)->tokensCoverContent(), "a stray ) stops the lex");
        docMgr->updateDocument(uri, "", 3);
        require(docMgr->getDocument(uri)->tokensCoverContent(), "an empty text lexes to END");
    });
}

} // namespace mtype::lsp::test
