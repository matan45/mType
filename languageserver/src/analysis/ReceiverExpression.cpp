#include "ReceiverExpression.hpp"

#include "ReceiverTypeResolver.hpp"

#include "../utils/MemoryFileReader.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/diagnostics/SourceFileCache.hpp"
#include "../../../mType/lexer/Lexer.hpp"
#include "../../../mType/parser/Parser.hpp"
#include "../../../mType/services/ImportManager.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        // Never a real document URI or path, so the SourceFileCache entry the
        // Lexer publishes can't clobber an open document's snippet source.
        constexpr const char* kScratchPath = "<mtype-lsp-receiver-expression>";

        // True when nothing but the one expression was in the text.
        bool consumedEverything(parser::Parser& parser)
        {
            auto rest = parser.parseProgram();
            auto* program = dynamic_cast<ast::nodes::statements::ProgramNode*>(rest.get());
            return program && program->getStatements().empty();
        }

        std::vector<std::string> parseAndResolve(const std::string& expressionText,
                                                 const std::shared_ptr<environment::Environment>& environment,
                                                 const std::vector<std::unique_ptr<ast::ASTNode>>* documentAst,
                                                 int cursorLine, int cursorCol,
                                                 const CompletionScope* scope)
        {
            auto reader = std::make_unique<MemoryFileReader>();
            reader->setContent(kScratchPath, expressionText);
            lexer::Lexer lexer(kScratchPath, std::move(reader));
            parser::Parser parser(lexer, std::make_unique<services::ImportManager>(),
                                  parser::ImportAliasMode::AsWritten);

            // The AST borrows from nothing the Lexer owns, but resolve while
            // both are alive anyway — no lifetime questions to answer.
            auto expression = parser.parseExpression();
            if (!expression || !consumedEverything(parser)) return {};
            const ReceiverTypeResolver resolver(environment, documentAst, cursorLine, cursorCol, scope);
            return resolver.memberTypeNames(resolver.resolve(expression.get()));
        }
    }

    std::vector<std::string> resolveReceiverExpressionTypes(
        const std::string& expressionText,
        const std::shared_ptr<environment::Environment>& environment,
        const std::vector<std::unique_ptr<ast::ASTNode>>* documentAst,
        int cursorLine, int cursorCol,
        const CompletionScope* scope)
    {
        if (expressionText.empty() || !environment) return {};
        std::vector<std::string> types;
        try {
            types = parseAndResolve(expressionText, environment, documentAst, cursorLine, cursorCol, scope);
        } catch (...) {
            // Lexer/parser errors on a half-typed receiver: no completion.
            types.clear();
        }
        diagnostics::SourceFileCache::instance().invalidate(kScratchPath);
        return types;
    }
}
