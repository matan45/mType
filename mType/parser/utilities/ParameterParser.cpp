#include "ParameterParser.hpp"
#include "NameValidator.hpp"
#include "AnnotationParser.hpp"
#include "../TypeParser.hpp"
#include "../TokenStream.hpp"
#include "../../ast/GenericType.hpp"
#include "../../errors/ParseException.hpp"
#include "../../errors/SourceLocation.hpp"
#include "../../token/TokenType.hpp"

namespace parser
{
    // --- MYT-110: annotation-aware parameter parsers ------------------------
    // These produce *Declaration structs carrying annotations. The legacy
    // pair-returning methods below delegate here and discard annotations so
    // existing call sites that don't care about annotations keep compiling.

    std::vector<ParameterDeclaration>
    ParameterParser::parseGenericParameterDeclList(TokenStream& stream, bool expectParentheses)
    {
        using namespace value;
        using namespace errors;
        using namespace token;

        std::vector<ParameterDeclaration> parameters;

        if (expectParentheses) {
            stream.expect(TokenType::LPAREN);
        }

        if (stream.current().type == TokenType::RPAREN) {
            if (expectParentheses) {
                stream.advance();
            }
            return parameters;
        }

        do {
            auto paramAnnotations = utilities::AnnotationParser::parseAnnotations(stream);

            const SourceLocation typeLocation = stream.location();
            auto paramType = TypeParser::parseGenericType(stream);
            TypeParser::requireValueType(*paramType, "A parameter", typeLocation);

            if (stream.current().type != TokenType::IDENTIFIER) {
                throw ParseException("Expected parameter name", stream.location());
            }

            std::string paramName = std::string(stream.current().stringValue);
            SourceLocation paramLocation = stream.location();
            NameValidator::validateIdentifierName(paramName, "Parameter", paramLocation);
            stream.advance();

            parameters.push_back({std::move(paramName), paramType, std::move(paramAnnotations)});

            if (stream.current().type == TokenType::COMMA) {
                stream.advance();
            } else {
                break;
            }
        } while (stream.current().type != TokenType::RPAREN);

        if (expectParentheses) {
            stream.expect(TokenType::RPAREN);
        }

        return parameters;
    }

    std::vector<TypedParameterDeclaration>
    ParameterParser::parseTypedParameterDeclList(TokenStream& stream, bool expectParentheses)
    {
        using namespace value;
        using namespace errors;
        using namespace token;

        std::vector<TypedParameterDeclaration> parameters;

        if (expectParentheses) {
            stream.expect(TokenType::LPAREN);
        }

        if (stream.current().type == TokenType::RPAREN) {
            if (expectParentheses) {
                stream.advance();
            }
            return parameters;
        }

        do {
            auto paramAnnotations = utilities::AnnotationParser::parseAnnotations(stream);

            const SourceLocation typeLocation = stream.location();
            TypeInfo typeInfo = TypeParser::parseTypeInfo(stream);
            TypeParser::requireValueType(typeInfo.baseType, "A parameter", typeLocation);
            // MYT-282: detect array form by the trailing "[]" — the parser
            // legacy-encodes arrays as TypeInfo{baseType=OBJECT,
            // className="int[]"} rather than introducing a real ARRAY tag.
            // ParameterType::forArray gets the precise full form so
            // signatures and overload-resolution keys distinguish `int[]`
            // from `string[]`, and `getTypeDisplayName(ParameterType)` no
            // longer collapses arrays to the coarse "array" string.
            ParameterType paramType = [&]() {
                const std::string& cn = typeInfo.className;
                const bool isArrayForm = cn.size() >= 2 &&
                    cn.compare(cn.size() - 2, 2, "[]") == 0;
                if (isArrayForm) {
                    return ParameterType::forArray(cn);
                }
                if (typeInfo.baseType == ValueType::OBJECT && !cn.empty()) {
                    return ParameterType::forClass(cn);
                }
                return ParameterType(typeInfo.baseType);
            }();
            paramType.nullable = typeInfo.isNullable;

            if (stream.current().type != TokenType::IDENTIFIER) {
                throw ParseException("Expected parameter name", stream.location());
            }

            std::string paramName = std::string(stream.current().stringValue);
            SourceLocation paramLocation = stream.location();
            NameValidator::validateIdentifierName(paramName, "Parameter", paramLocation);
            stream.advance();

            parameters.push_back({std::move(paramName), paramType, std::move(paramAnnotations)});

            if (stream.current().type == TokenType::COMMA) {
                stream.advance();
            } else {
                break;
            }
        } while (stream.current().type != TokenType::RPAREN);

        if (expectParentheses) {
            stream.expect(TokenType::RPAREN);
        }

        return parameters;
    }

    // --- Legacy wrappers (discard annotations to preserve old API) ----------

    std::vector<std::pair<std::string, value::ValueType>>
    ParameterParser::parseParameterList(TokenStream& stream, bool expectParentheses)
    {
        using namespace value;
        using namespace errors;
        using namespace token;

        std::vector<std::pair<std::string, ValueType>> parameters;

        if (expectParentheses) stream.expect(TokenType::LPAREN);

        if (stream.current().type == TokenType::RPAREN) {
            if (expectParentheses) stream.advance();
            return parameters;
        }

        do {
            // MYT-110: consume and discard any `@X` chain for syntactic
            // consistency with the other parameter parsers. ValueType
            // callers don't track annotations.
            (void)utilities::AnnotationParser::parseAnnotations(stream);

            ValueType paramType = TypeParser::parseType(stream);

            if (stream.current().type != TokenType::IDENTIFIER) {
                throw ParseException("Expected parameter name", stream.location());
            }

            std::string paramName = std::string(stream.current().stringValue);
            SourceLocation paramLocation = stream.location();
            NameValidator::validateIdentifierName(paramName, "Parameter", paramLocation);
            stream.advance();

            parameters.emplace_back(std::move(paramName), paramType);

            if (stream.current().type == TokenType::COMMA) {
                stream.advance();
            } else {
                break;
            }
        } while (stream.current().type != TokenType::RPAREN);

        if (expectParentheses) stream.expect(TokenType::RPAREN);
        return parameters;
    }

    std::vector<std::pair<std::string, std::shared_ptr<ast::GenericType>>>
    ParameterParser::parseGenericParameterList(TokenStream& stream, bool expectParentheses)
    {
        auto decls = parseGenericParameterDeclList(stream, expectParentheses);
        std::vector<std::pair<std::string, std::shared_ptr<ast::GenericType>>> result;
        result.reserve(decls.size());
        for (auto& d : decls) {
            result.emplace_back(std::move(d.name), std::move(d.type));
        }
        return result;
    }

    std::vector<std::pair<std::string, value::ParameterType>>
    ParameterParser::parseParameterListWithTypes(TokenStream& stream, bool expectParentheses)
    {
        auto decls = parseTypedParameterDeclList(stream, expectParentheses);
        std::vector<std::pair<std::string, value::ParameterType>> result;
        result.reserve(decls.size());
        for (auto& d : decls) {
            result.emplace_back(std::move(d.name), std::move(d.type));
        }
        return result;
    }
}
