#include "BestEffortLexer.hpp"

#include "../utils/MemoryFileReader.hpp"

#include "../../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../../mType/lexer/Lexer.hpp"
#include "../../../mType/token/TokenType.hpp"

#include <algorithm>
#include <exception>
#include <memory>
#include <utility>

namespace mtype::lsp::analysis {

LexedTokens lexBestEffort(const std::string& uri, const std::string& content) {
    LexedTokens lexed;
    try {
        auto reader = std::make_unique<MemoryFileReader>();
        reader->setContent(uri, content);
        lexer::Lexer lex(uri, std::move(reader));

        token::Token tok;
        do {
            tok = lex.getNextToken();
            lexed.tokens.push_back(tok);
        } while (tok.type != token::TokenType::END);
    } catch (const std::exception& e) {
        lexed.error = ::diagnostics::fromException(e);
    }
    return lexed;
}

namespace {

bool isSameReport(const ::diagnostics::Diagnostic& a, const ::diagnostics::Diagnostic& b) {
    const auto& as = a.primarySpan.start;
    const auto& bs = b.primarySpan.start;
    return a.code == b.code && a.message == b.message
        && as.getFilename() == bs.getFilename()
        && as.getLine() == bs.getLine() && as.getColumn() == bs.getColumn();
}

} // namespace

void appendUnlessReported(std::vector<::diagnostics::Diagnostic>& diagnostics,
                          ::diagnostics::Diagnostic diagnostic) {
    const bool reported = std::any_of(diagnostics.begin(), diagnostics.end(),
        [&](const ::diagnostics::Diagnostic& d) { return isSameReport(d, diagnostic); });
    if (!reported) diagnostics.push_back(std::move(diagnostic));
}

} // namespace mtype::lsp::analysis
