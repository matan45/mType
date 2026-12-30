#include "ParseContext.hpp"
#include "Parser.hpp"
#include "../errors/ParseException.hpp"
#include <string>

namespace parser
{
    void ParserContextState::throwNestedTooDeeply(const errors::SourceLocation& location)
    {
        throw errors::ParseException("Parser recursion depth exceeded maximum of " +
            std::to_string(constants::security::MAX_PARSER_RECURSION_DEPTH), location);
    }

    void ParserContextState::throwTreeTooTall(const errors::SourceLocation& location)
    {
        throw errors::ParseException(
            "Code is chained or nested too deeply (more than " +
            std::to_string(constants::security::MAX_SYNTAX_TREE_HEIGHT) +
            " levels; a call or member access counts as " + std::to_string(POSTFIX_WEIGHT) +
            ", a statement as " + std::to_string(STATEMENT_WEIGHT) +
            "). Split it up, for example with local variables, or use a switch instead of a long else-if chain",
            location);
    }

    std::unique_ptr<ASTNode> ParseContext::parseStatement()
    {
        return parser->parseStatement();
    }

    std::unique_ptr<ASTNode> ParseContext::parseExpression()
    {
        return parser->parseExpression();
    }

    std::unique_ptr<ASTNode> ParseContext::parseClass()
    {
        return parser->parseClass();
    }

    std::unique_ptr<ASTNode> ParseContext::parseInterface()
    {
        return parser->parseInterface();
    }

    std::unique_ptr<ASTNode> ParseContext::parseAnnotationDeclaration()
    {
        return parser->parseAnnotationDeclaration();
    }

    std::unique_ptr<ASTNode> ParseContext::parseNewExpression()
    {
        return parser->parseNewExpression();
    }
}
