#include "ParserUtils.hpp"
#include <algorithm>
#include <cctype>
#include "../TokenStream.hpp"
#include "../../ast/ASTNode.hpp"
#include "../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../errors/ParseException.hpp"
#include "../../errors/SourceLocation.hpp"

namespace parser
{
    void ParserUtils::throwPrimitiveInGeneric(
        TokenStream& stream,
        std::string_view primitiveName,
        std::string_view boxedName)
    {
        using namespace errors;
        throw ParseException(
            "Primitive type '" + std::string(primitiveName) +
            "' cannot be used as generic type argument. Use boxed type '" +
            std::string(boxedName) + "' instead",
            stream.location());
    }

    std::unique_ptr<ast::ASTNode> ParserUtils::parseBinaryOperators(
        TokenStream& stream,
        std::function<std::unique_ptr<ast::ASTNode>()> parseNext,
        const std::vector<token::TokenType>& operators)
    {
        using namespace token;

        auto left = parseNext();

        while (std::find(operators.begin(), operators.end(), stream.current().type) != operators.end())
        {
            TokenType op = stream.current().type;
            errors::SourceLocation opLocation = stream.current().location;
            stream.advance();
            auto right = parseNext();
            left = std::make_unique<ast::nodes::expressions::BinaryExpNode>(
                std::move(left), op, std::move(right), opLocation);
        }

        return left;
    }

    token::TokenType ParserUtils::compoundToBinaryOperator(token::TokenType compoundOp)
    {
        using namespace token;
        using namespace errors;

        switch (compoundOp)
        {
        case TokenType::PLUS_ASSIGN: return TokenType::PLUS;
        case TokenType::MINUS_ASSIGN: return TokenType::MINUS;
        case TokenType::MULTIPLY_ASSIGN: return TokenType::MULTIPLY;
        case TokenType::DIVIDE_ASSIGN: return TokenType::DIVIDE;
        case TokenType::MODULO_ASSIGN: return TokenType::MODULO;
        default:
            throw ParseException("Invalid compound assignment operator", SourceLocation());
        }
    }

    std::vector<std::string> ParserUtils::parseInterfaceList(TokenStream& stream, std::string_view keywordName)
    {
        using namespace token;
        using namespace errors;

        std::vector<std::string> interfaces;

        do
        {
            if (stream.current().type != TokenType::IDENTIFIER)
            {
                std::string message = "Expected interface name after '" + std::string(keywordName) + "'";
                throw ParseException(message, stream.location());
            }

            std::string interfaceName = std::string(stream.current().stringValue);
            stream.advance();

            if (stream.current().type == TokenType::LESS)
            {
                interfaceName += parseNestedGenericExpression(stream);
            }

            interfaces.push_back(interfaceName);

            if (stream.current().type == TokenType::COMMA)
            {
                stream.advance();
            }
            else
            {
                break;
            }
        }
        while (true);

        return interfaces;
    }

    std::string ParserUtils::parseNestedGenericExpression(TokenStream& stream)
    {
        using namespace token;

        std::string result = "<";
        int depth = 1;
        stream.advance();

        while (depth > 0 && !stream.isAtEnd())
        {
            const TokenType type = stream.current().type;
            if (type == TokenType::LESS)
            {
                depth++;
                result += "<";
                stream.advance();
            }
            else if (type == TokenType::GREATER || type == TokenType::RIGHT_SHIFT)
            {
                appendClosingAngle(stream, result, depth);
            }
            else
            {
                appendGenericArgumentToken(stream, result);
            }
        }

        return result;
    }

    void ParserUtils::appendClosingAngle(TokenStream& stream, std::string& result, int& depth)
    {
        using namespace token;

        if (stream.current().type == TokenType::GREATER)
        {
            depth--;
            result += ">";
            stream.advance();
            return;
        }

        // RIGHT_SHIFT: at depth 1 only one '>' closes this expression; the
        // other half is left pending on the stream for the caller.
        if (depth == 1)
        {
            depth--;
            result += ">";
            stream.expectGreaterForGeneric();
        }
        else
        {
            depth -= 2;
            result += ">>";
            stream.advance();
        }
    }

    void ParserUtils::appendGenericArgumentToken(TokenStream& stream, std::string& result)
    {
        using namespace token;
        using namespace errors;

        switch (stream.current().type)
        {
        case TokenType::IDENTIFIER:
            result += std::string(stream.current().stringValue);
            break;
        case TokenType::COMMA:
            result += ",";
            break;
        case TokenType::SCOPE:
            result += "::";
            break;
        case TokenType::VOID:
            result += "void";
            break;
        case TokenType::LBRACKET:
            appendArraySuffix(stream, result);
            return;
        case TokenType::QUESTION:
            // MYT-596: this textual form does not carry nullable type
            // arguments yet, so `?` is consumed and dropped (as it always was).
            break;
        case TokenType::INT:
            appendPrimitiveArrayElement(stream, result, "int", "Int");
            return;
        case TokenType::FLOAT:
            appendPrimitiveArrayElement(stream, result, "float", "Float");
            return;
        case TokenType::BOOL:
            appendPrimitiveArrayElement(stream, result, "bool", "Bool");
            return;
        case TokenType::STRING_TYPE:
            appendPrimitiveArrayElement(stream, result, "string", "String");
            return;
        default:
            // MYT-599: unknown tokens used to be skipped silently, so
            // `new Bx<123>()` became the diamond form `Bx<>`.
            throw ParseException(
                "Unexpected token in generic type arguments: expected a type name, ',', '[]' or '>'",
                stream.location());
        }
        stream.advance();
    }

    void ParserUtils::appendArraySuffix(TokenStream& stream, std::string& result)
    {
        using namespace token;
        using namespace errors;

        // `[]` must follow a type: a name, a closing '>' or another `[]`.
        const char last = result.back();
        if (!(std::isalnum(static_cast<unsigned char>(last)) || last == '_' || last == '>' || last == ']'))
        {
            throw ParseException("Expected a type name before '[]' in generic type arguments",
                                 stream.location());
        }

        stream.advance(); // consume '['
        if (stream.current().type != TokenType::RBRACKET)
        {
            throw ParseException("Expected ']' after '[' in generic type arguments", stream.location());
        }
        stream.advance(); // consume ']'
        result += "[]";
    }

    void ParserUtils::appendPrimitiveArrayElement(
        TokenStream& stream,
        std::string& result,
        std::string_view primitiveName,
        std::string_view boxedName)
    {
        // MYT-599: `int[]` is an array, which is an object, so it is a valid
        // type argument (TypeParser already accepts it). A bare primitive is not.
        if (stream.peek().type != token::TokenType::LBRACKET)
        {
            throwPrimitiveInGeneric(stream, primitiveName, boxedName);
        }
        result += primitiveName;
        stream.advance();
    }
}
