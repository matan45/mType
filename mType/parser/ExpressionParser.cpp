#include "ExpressionParser.hpp"
#include <cctype>
#include <cstddef>
#include <exception>
#include <string_view>
#include "LambdaParser.hpp"
#include "TypeParser.hpp"
#include "utilities/AsyncValidator.hpp"
#include "utilities/ParserUtils.hpp"
#include "utilities/QualifiedNameParser.hpp"
#include "../ast/nodes/classes/MemberAccessNode.hpp"
#include "../ast/nodes/classes/MethodCallNode.hpp"
#include "../ast/nodes/classes/SuperConstructorCallNode.hpp"
#include "../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../ast/nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../ast/nodes/classes/ThisConstructorCallNode.hpp"
#include "../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../ast/nodes/expressions/AwaitExpression.hpp"
#include "../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../ast/nodes/expressions/BoolNode.hpp"
#include "../ast/nodes/expressions/CastExpression.hpp"
#include "../ast/nodes/expressions/FloatNode.hpp"
#include "../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../ast/nodes/expressions/InstanceOfExpression.hpp"
#include "../ast/nodes/expressions/IntegerNode.hpp"
#include "../ast/nodes/expressions/LambdaNode.hpp"
#include "../ast/nodes/expressions/NullNode.hpp"
#include "../ast/nodes/expressions/StringNode.hpp"
#include "../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../ast/nodes/expressions/VariableNode.hpp"
#include "../ast/nodes/functions/FunctionCallNode.hpp"
#include "../ast/nodes/statements/AssignmentNode.hpp"
#include "../ast/nodes/statements/IndexAssignmentNode.hpp"
#include "../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../constants/StdlibContract.hpp"
#include "../errors/MissingSemicolonException.hpp"
#include "../errors/ParseException.hpp"

namespace parser
{
    using namespace ast::nodes::expressions;
    using namespace ast::nodes::functions;
    using namespace ast::nodes::statements;
    using namespace ast::nodes::classes;
    using namespace token;
    using namespace value;
    using namespace errors;

    namespace
    {
        // Sets a flag until the end of the scope.
        class FlagScope
        {
        public:
            FlagScope(bool& target, bool value) : flag(target), previous(target) { flag = value; }
            ~FlagScope() { flag = previous; }
            FlagScope(const FlagScope&) = delete;
            FlagScope& operator=(const FlagScope&) = delete;

        private:
            bool& flag;
            bool previous;
        };
    }

    // ============================================================
    // Construction and BaseParser-equivalent helpers
    // ============================================================

    ExpressionParser::ExpressionParser(TokenStream& stream, ParseContext& ctx)
        : tokenStream(stream), context(ctx)
    {
    }

    void ExpressionParser::expectToken(TokenType type)
    {
        if (!tokenStream.check(type))
        {
            if (type == TokenType::SEMICOLON)
            {
                throw MissingSemicolonException(tokenStream.current().location);
            }
            throw ParseException("Expected token but found different token", tokenStream.current().location);
        }
        tokenStream.advance();
    }

    bool ExpressionParser::tryConsumeToken(TokenType type)
    {
        if (tokenStream.check(type))
        {
            tokenStream.advance();
            return true;
        }
        return false;
    }

    const Token& ExpressionParser::currentToken() const
    {
        return tokenStream.current();
    }

    bool ExpressionParser::isAtEnd() const
    {
        return tokenStream.isAtEnd();
    }

    // ============================================================
    // Top-level parseExpression + parseAssignment
    // ============================================================

    std::unique_ptr<ASTNode> ExpressionParser::parseExpression()
    {
        const FlagScope scope(readsMatchLabel, false);
        return parseAssignment();
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseAssignment()
    {
        auto expr = parseLambda();

        if (tokenStream.current().type == TokenType::ASSIGN ||
            tokenStream.current().type == TokenType::PLUS_ASSIGN ||
            tokenStream.current().type == TokenType::MINUS_ASSIGN ||
            tokenStream.current().type == TokenType::MULTIPLY_ASSIGN ||
            tokenStream.current().type == TokenType::DIVIDE_ASSIGN ||
            tokenStream.current().type == TokenType::MODULO_ASSIGN)
        {
            auto variableNode = dynamic_cast<VariableNode*>(expr.get());
            auto memberAccessNode = dynamic_cast<MemberAccessNode*>(expr.get());
            auto superMemberAccessNode = dynamic_cast<SuperMemberAccessNode*>(expr.get());
            auto indexAccessNode = dynamic_cast<IndexAccessNode*>(expr.get());

            if (!variableNode && !memberAccessNode && !superMemberAccessNode && !indexAccessNode)
            {
                throw ParseException("Invalid assignment target", tokenStream.current().location);
            }

            TokenType opType = tokenStream.current().type;
            SourceLocation assignmentLocation = tokenStream.current().location;
            tokenStream.advance();
            auto rightExpr = parseAssignedValue(assignmentLocation);

            if (superMemberAccessNode)
            {
                return handleSuperMemberAssignment(superMemberAccessNode, opType, std::move(rightExpr), assignmentLocation);
            }
            else if (memberAccessNode)
            {
                return handleMemberAssignment(memberAccessNode, opType, std::move(rightExpr), assignmentLocation);
            }
            else if (indexAccessNode)
            {
                return handleIndexAssignment(indexAccessNode, opType, std::move(rightExpr), assignmentLocation);
            }
            else if (variableNode)
            {
                return handleVariableAssignment(variableNode, opType, std::move(rightExpr), assignmentLocation);
            }
        }

        return expr;
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseAssignedValue(const SourceLocation& assignmentLocation)
    {
        // Right-associative: `a = b = c = ...` recurses once per `=`.
        ParserContextState::RecursionDepthGuard depthGuard(context.getContextState(), assignmentLocation);
        auto value = parseAssignment();
        context.getContextState().growTree(ParserContextState::EXPRESSION_WEIGHT, assignmentLocation);
        return value;
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseLambda()
    {
        if (tokenStream.check(TokenType::ASYNC))
        {
            return parseAsyncLambda();
        }
        if (isLambdaStart())
        {
            return LambdaParser(tokenStream, context).parseLambda();
        }
        return parseConditional(/*lambdaBranches*/ true);
    }

    // `async n -> ...`, also as `async (n -> ...)`.
    std::unique_ptr<ASTNode> ExpressionParser::parseAsyncLambda()
    {
        const SourceLocation location = tokenStream.current().location;
        expectToken(TokenType::ASYNC);

        // An async lambda may await wherever it is written.
        ParseContext::AsyncContextGuard asyncGuard(context.getContextState(), true);
        std::unique_ptr<ASTNode> operand;
        if (isLambdaStart())
        {
            operand = LambdaParser(tokenStream, context).parseLambda();
        }
        else if (tokenStream.check(TokenType::LPAREN))
        {
            operand = parseParenthesizedExpression();
        }
        auto* lambda = dynamic_cast<LambdaNode*>(operand.get());
        if (!lambda && tokenStream.check(TokenType::FUNCTION))
        {
            utilities::AsyncValidator::raiseAsyncBeforeFunction(location);
        }
        if (!lambda)
        {
            throw ParseException("'async' belongs in front of a lambda: 'async n -> ...'", location);
        }
        lambda->setIsAsync(true);
        return operand;
    }

    // ============================================================
    // Binary operators (absorbed from BinaryOperatorParser)
    // ============================================================

    std::unique_ptr<ASTNode> ExpressionParser::parseTernary()
    {
        const FlagScope scope(readsMatchLabel, true);
        return parseConditional(/*lambdaBranches*/ false);
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseConditional(bool lambdaBranches)
    {
        const auto parseBranch = [&] { return lambdaBranches ? parseLambda() : parseTernary(); };
        ParserContextState::RecursionDepthGuard depthGuard(context.getContextState(), tokenStream.current().location);

        auto expr = parseLogicalOr();

        if (tokenStream.check(TokenType::QUESTION))
        {
            SourceLocation questionLocation = tokenStream.current().location;
            tokenStream.advance();
            auto trueExpr = parseBranch();
            expectToken(TokenType::COLON);
            auto falseExpr = parseBranch();
            context.getContextState().growTree(ParserContextState::EXPRESSION_WEIGHT, questionLocation);
            return std::make_unique<TernaryExpNode>(std::move(expr), std::move(trueExpr), std::move(falseExpr),
                                                    questionLocation);
        }

        return expr;
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseLogicalOr()
    {
        return parseBinaryLevel(
            [this]() { return parseLogicalAnd(); },
            {TokenType::OR}
        );
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseLogicalAnd()
    {
        return parseBinaryLevel(
            [this]() { return parseBitwiseOr(); },
            {TokenType::AND}
        );
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseBitwiseOr()
    {
        return parseBinaryLevel(
            [this]() { return parseBitwiseXor(); },
            {TokenType::BITWISE_OR}
        );
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseBitwiseXor()
    {
        return parseBinaryLevel(
            [this]() { return parseBitwiseAnd(); },
            {TokenType::BITWISE_XOR}
        );
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseBitwiseAnd()
    {
        return parseBinaryLevel(
            [this]() { return parseEquality(); },
            {TokenType::BITWISE_AND}
        );
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseEquality()
    {
        return parseBinaryLevel(
            [this]() { return parseComparison(); },
            {TokenType::EQUALS, TokenType::NOT_EQUALS}
        );
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseComparison()
    {
        return parseBinaryLevel(
            [this]() { return parseIsClassOf(); },
            {TokenType::LESS, TokenType::LESS_EQUALS, TokenType::GREATER, TokenType::GREATER_EQUALS}
        );
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseIsClassOf()
    {
        auto left = parseShift();

        while (tokenStream.check(TokenType::ISCLASSOF))
        {
            context.getContextState().growTree(ParserContextState::EXPRESSION_WEIGHT, tokenStream.current().location);
            left = parseInstanceOfExpression(std::move(left));
        }

        return left;
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseShift()
    {
        return parseBinaryLevel(
            [this]() { return parseAdditive(); },
            {TokenType::LEFT_SHIFT, TokenType::RIGHT_SHIFT}
        );
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseAdditive()
    {
        return parseBinaryLevel(
            [this]() { return parseMultiplicative(); },
            {TokenType::PLUS, TokenType::MINUS}
        );
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseMultiplicative()
    {
        return parseBinaryLevel(
            [this]() { return parseUnary(); },
            {TokenType::MULTIPLY, TokenType::DIVIDE, TokenType::MODULO}
        );
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseBinaryLevel(
        std::function<std::unique_ptr<ASTNode>()> parseNext,
        const std::vector<TokenType>& operators)
    {
        ParserContextState::RecursionDepthGuard depthGuard(context.getContextState(), tokenStream.current().location);

        // Thrown only after the handler has ended: MSVC keeps the native stack
        // of a handler that throws, and with ten of these levels per
        // parenthesis the depth limit's own error overflowed it.
        std::exception_ptr failure;
        try
        {
            return ParserUtils::parseBinaryOperators(tokenStream, context.getContextState(), parseNext, operators);
        }
        catch (const ParseException&)
        {
            failure = std::current_exception();
        }
        catch (const std::exception& e)
        {
            failure = std::make_exception_ptr(ParseException(
                "Binary operator parsing failed: " + std::string(e.what()), tokenStream.current().location));
        }
        std::rethrow_exception(failure);
    }

    // ============================================================
    // Unary (absorbed from UnaryOperatorParser)
    // ============================================================

    std::unique_ptr<ASTNode> ExpressionParser::parseUnary()
    {
        ParserContextState::RecursionDepthGuard depthGuard(context.getContextState(), tokenStream.current().location);

        if (canParseCast())
        {
            return parseCastExpression();
        }

        if (tokenStream.current().type == TokenType::AWAIT)
        {
            SourceLocation awaitLocation = tokenStream.current().location;
            tokenStream.advance();

            if (context.isInsideConstructorBody() && !context.isInsideAsyncFunction())
            {
                throw ParseException("'await' cannot be used inside constructors (constructors cannot be async)",
                                     awaitLocation);
            }

            bool isInNonAsyncFunction = context.isInsideFunctionBody() && !context.isInsideAsyncFunction();

            if (isInNonAsyncFunction)
            {
                throw ParseException("'await' can only be used inside async functions or at the top level",
                                     awaitLocation);
            }

            auto expression = parseUnary();
            context.getContextState().growTree(ParserContextState::EXPRESSION_WEIGHT, awaitLocation);
            return std::make_unique<AwaitExpression>(std::move(expression), awaitLocation);
        }

        switch (tokenStream.current().type)
        {
        case TokenType::NOT:
        case TokenType::MINUS:
        case TokenType::PLUS:
        case TokenType::INCREMENT:
        case TokenType::DECREMENT:
        case TokenType::BITWISE_NOT:
            {
                TokenType op = tokenStream.current().type;
                SourceLocation opLocation = tokenStream.current().location;
                tokenStream.advance();
                auto operand = parseUnary();
                context.getContextState().growTree(ParserContextState::EXPRESSION_WEIGHT, opLocation);
                return std::make_unique<UnaryExpNode>(op, std::move(operand), UnaryPosition::PREFIX, opLocation);
            }
        default:
            break;
        }

        return parsePostfix();
    }

    // ============================================================
    // Cast / instanceof (absorbed from CastParser)
    // ============================================================

    namespace
    {
        bool isPrimitiveTypeKeyword(TokenType type)
        {
            return type == TokenType::INT || type == TokenType::FLOAT ||
                   type == TokenType::BOOL || type == TokenType::STRING_TYPE;
        }

        // MYT-600: a `[` in a call-site type-argument list is only the `[]` of an
        // array type, so it must directly follow a type (a name, a primitive
        // keyword, a closing '>' or another `[]`). An index (`a < b[i] > (c)`)
        // has something between the brackets and stays a comparison.
        bool canPrecedeArraySuffix(TokenType previous)
        {
            return previous == TokenType::IDENTIFIER || isPrimitiveTypeKeyword(previous) ||
                   previous == TokenType::RBRACKET || previous == TokenType::GREATER ||
                   previous == TokenType::RIGHT_SHIFT;
        }

        // An array suffix, whatever it follows: the `[]` of `Int?[]`.
        bool isEmptyBracketsAt(const TokenStream& stream, size_t offset)
        {
            return stream.peekAhead(offset).type == TokenType::LBRACKET &&
                   stream.peekAhead(offset + 1).type == TokenType::RBRACKET;
        }

        // The `[` at `offset` is the `[]` of an array type argument.
        bool isArraySuffixAt(const TokenStream& stream, size_t offset, TokenType previous)
        {
            return canPrecedeArraySuffix(previous) &&
                   stream.peekAhead(offset + 1).type == TokenType::RBRACKET;
        }

        // MYT-605: the `[` at `offset` is an array suffix missing its `]`
        // (`Ids::id<Num[>(a)`). No expression has a `[` followed by `>` or
        // `,`, so this is a broken type-argument list, and the type-argument
        // parser reports the missing `]` (the MYT-600 diagnostic).
        bool isUnclosedArraySuffixAt(const TokenStream& stream, size_t offset, TokenType previous)
        {
            const TokenType next = stream.peekAhead(offset + 1).type;
            return canPrecedeArraySuffix(previous) &&
                   (next == TokenType::GREATER || next == TokenType::RIGHT_SHIFT || next == TokenType::COMMA);
        }

        // MYT-605: `(name)` is a cast only when an operand follows the `)`, as
        // in Java. Otherwise it is a parenthesized expression: `n[1] > (i);`,
        // `(i) + 1`, `f((i))`, `(obj).m()`. `-`, `+`, `++`, `--` and `[` are
        // operators after a parenthesized name, so they never start a cast
        // operand. `this` lexes as IDENTIFIER.
        bool canStartCastOperand(TokenType type)
        {
            switch (type)
            {
            case TokenType::IDENTIFIER:
            case TokenType::INT_NUMBER:
            case TokenType::FLOAT_NUMBER:
            case TokenType::STRING_LITERAL:
            case TokenType::NULL_LITERAL:
            case TokenType::TRUE:
            case TokenType::FALSE:
            case TokenType::INTERP_STRING_BEGIN:
            case TokenType::LPAREN:
            case TokenType::NEW:
            case TokenType::NOT:
            case TokenType::BITWISE_NOT:
            case TokenType::AWAIT:
            case TokenType::ASYNC:
            case TokenType::SUPER:
                return true;
            default:
                return false;
            }
        }

        // Whether an expression can start with `type`.
        bool canStartOperand(TokenType type)
        {
            switch (type)
            {
            case TokenType::MINUS:
            case TokenType::PLUS:
            case TokenType::INCREMENT:
            case TokenType::DECREMENT:
            case TokenType::LBRACKET:
                return true;
            default:
                return canStartCastOperand(type);
            }
        }

        // How a type-argument list starting at a `<` ends.
        enum class TypeArgsEnd
        {
            Closed,    // matching `>` found; `after` is the offset past it
            Unclosed,  // `Name[` followed by `>` / `,`: a broken list (MYT-600)
            NotTypeArgs
        };

        struct TypeArgsScan
        {
            TypeArgsEnd end = TypeArgsEnd::NotTypeArgs;
            size_t after = 0;
        };

        // `offset` is past the `?` of a nullable type argument. `Int?[]` is no
        // type, but the type parser is the one to say so.
        bool endsTypeArgument(const TokenStream& stream, size_t offset)
        {
            const TokenType type = stream.peekAhead(offset).type;
            return type == TokenType::COMMA || type == TokenType::GREATER || type == TokenType::RIGHT_SHIFT ||
                   isArraySuffixAt(stream, offset, TokenType::IDENTIFIER);
        }

        // MYT-610: non-consuming scan of the type-argument list whose `<` is
        // at peekAhead(lessOffset) (0 = the current token). Depth counts
        // nested lists, a `>>` closes two (one closing more lists than are
        // open is a shift), `[]` follows a type, and a `?` the end of an
        // argument (`f<Int?>(x)`; any other `?`, as in `a < b ? c > (d) : e`,
        // is a conditional).
        TypeArgsScan scanTypeArgumentList(const TokenStream& stream, size_t lessOffset)
        {
            int depth = 1;
            TokenType previous = TokenType::LESS;
            for (size_t offset = lessOffset + 1; offset <= lessOffset + 100; ++offset)
            {
                TokenType type = stream.peekAhead(offset).type;
                if (type == TokenType::LESS)
                {
                    depth++;
                }
                else if (type == TokenType::GREATER || type == TokenType::RIGHT_SHIFT)
                {
                    depth -= (type == TokenType::GREATER) ? 1 : 2;
                    if (depth <= 0)
                    {
                        return depth == 0 ? TypeArgsScan{TypeArgsEnd::Closed, offset + 1} : TypeArgsScan{};
                    }
                }
                else if (type == TokenType::LBRACKET && isArraySuffixAt(stream, offset, previous))
                {
                    type = TokenType::RBRACKET;
                    ++offset; // the `]`
                }
                else if (type == TokenType::QUESTION && endsTypeArgument(stream, offset + 1) &&
                         (previous == TokenType::IDENTIFIER || previous == TokenType::GREATER ||
                          previous == TokenType::RBRACKET || isPrimitiveTypeKeyword(previous)))
                {
                    // `Int?`, `Int?[]`: keep `previous` as the type it follows.
                    continue;
                }
                else if (type != TokenType::IDENTIFIER && type != TokenType::COMMA &&
                         !isPrimitiveTypeKeyword(type))
                {
                    // An unclosed `Name[` is a broken type-argument list
                    // (MYT-605); END, a `[` with an index, anything else is not.
                    const bool unclosed = type == TokenType::LBRACKET &&
                                          isUnclosedArraySuffixAt(stream, offset, previous);
                    return unclosed ? TypeArgsScan{TypeArgsEnd::Unclosed, 0} : TypeArgsScan{};
                }
                previous = type;
            }
            return {};
        }

        // A name or primitive keyword (`first`) and the tokens from `offset` on,
        // read as a type: `Name`, `Name<...>`, `Name[]...`.
        struct TypeScan
        {
            bool isType = false;
            // Type arguments or `[]`: never an expression.
            bool unambiguous = false;
            size_t after = 0; // offset past the type; 0: a broken list, the type parser reports it
        };

        TypeScan scanType(const TokenStream& stream, TokenType first, size_t offset)
        {
            TokenType previous = first;
            bool unambiguous = false;
            if (stream.peekAhead(offset).type == TokenType::LESS)
            {
                const TypeArgsScan args = scanTypeArgumentList(stream, offset);
                if (args.end == TypeArgsEnd::Unclosed)
                {
                    // A broken type: commit so the type parser reports it.
                    return {true, true, 0};
                }
                if (args.end != TypeArgsEnd::Closed)
                {
                    return {};
                }
                offset = args.after;
                previous = TokenType::GREATER;
                unambiguous = true;
            }
            while (true)
            {
                // MYT-749: the `?` of `Int?[]` too.
                const size_t bracket = stream.peekAhead(offset).type == TokenType::QUESTION ? offset + 1 : offset;
                if (stream.peekAhead(bracket).type != TokenType::LBRACKET || !isArraySuffixAt(stream, bracket, previous))
                {
                    break;
                }
                offset = bracket + 2;
                previous = TokenType::RBRACKET;
                unambiguous = true;
            }
            return {true, unambiguous, offset};
        }

        // MYT-610: the tokens after `(` (peekAhead(1) is a name) read as a
        // type ending at its `)`. With type arguments, `[]` or `?` it is a
        // cast whatever follows the `)` (javac's rule).
        bool isCastType(const TokenStream& stream)
        {
            const TypeScan type = scanType(stream, stream.peekAhead(1).type, 2);
            if (!type.isType || type.after == 0)
            {
                return type.isType;
            }
            const bool nullable = stream.peekAhead(type.after).type == TokenType::QUESTION;
            const size_t close = type.after + (nullable ? 1 : 0);
            return stream.peekAhead(close).type == TokenType::RPAREN &&
                   (type.unambiguous || nullable || canStartCastOperand(stream.peekAhead(close + 1).type));
        }
    }

    bool ExpressionParser::canParseCast() const
    {
        if (!tokenStream.check(TokenType::LPAREN))
        {
            return false;
        }
        try
        {
            return isCastExpression();
        }
        catch (...)
        {
            return false;
        }
    }

    bool ExpressionParser::isCastExpression() const
    {
        Token nextToken = tokenStream.peek();
        TokenType type = nextToken.type;

        if (type == TokenType::INT || type == TokenType::FLOAT ||
            type == TokenType::BOOL || type == TokenType::STRING_TYPE ||
            type == TokenType::VOID)
        {
            return true;
        }

        if (type == TokenType::IDENTIFIER)
        {
            // MYT-610: a cast needs a whole type up to its `)` (the uppercase
            // `X<` / `X[` guess misread `(MAX < n)` and `(ARR[0])`). A plain
            // `(name)` is a cast only before an operand (MYT-605); a type with
            // arguments, `[]` or `?` always is. `(Name?)` is a cast so the
            // nullable-cast diagnostic fires.
            return isCastType(tokenStream);
        }

        return false;
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseCastExpression()
    {
        SourceLocation startLoc = tokenStream.current().location;

        expectToken(TokenType::LPAREN);

        SourceLocation typeStart = tokenStream.current().location;
        auto targetType = TypeParser::parseGenericType(tokenStream);

        if (targetType->isNullable())
        {
            throw ParseException(
                "Nullable cast syntax (T?) is not supported. "
                "Cast to T and assign to a T? variable, or use null directly.",
                typeStart);
        }

        expectToken(TokenType::RPAREN);

        // As in Java, a cast can be followed by a lambda without parentheses.
        const bool castsLambda = tokenStream.check(TokenType::ASYNC) || (!readsMatchLabel && isLambdaStart());
        auto expr = castsLambda ? parseLambda() : parseUnary();
        context.getContextState().growTree(ParserContextState::EXPRESSION_WEIGHT, startLoc);

        return std::make_unique<CastExpression>(
            std::move(expr),
            std::move(targetType),
            startLoc
        );
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseInstanceOfExpression(std::unique_ptr<ASTNode> left)
    {
        SourceLocation loc = tokenStream.current().location;

        if (!tokenStream.check(TokenType::ISCLASSOF))
        {
            throw ParseException("Expected 'isClassOf'", tokenStream.current().location);
        }
        tokenStream.advance();

        // `x isClassOf Q ? a : b` is a conditional: the `?` is the type's only
        // where no operand follows it.
        auto targetType = TypeParser::parseNonNullType(tokenStream);
        if (tokenStream.check(TokenType::QUESTION) && !canStartOperand(tokenStream.peek().type))
        {
            TypeParser::parseNullableSuffix(tokenStream, *targetType);
        }

        return std::make_unique<InstanceOfExpression>(
            std::move(left),
            std::move(targetType),
            loc
        );
    }

    // ============================================================
    // Postfix (absorbed from PostfixOperatorParser)
    // ============================================================

    std::unique_ptr<ASTNode> ExpressionParser::parsePostfix()
    {
        ParserContextState::RecursionDepthGuard depthGuard(context.getContextState(), tokenStream.current().location);

        auto expr = parsePrimary();
        return parsePostfixOperations(std::move(expr));
    }

    std::unique_ptr<ASTNode> ExpressionParser::parsePostfixOperations(std::unique_ptr<ASTNode> expr)
    {
        while (true)
        {
            if (tokenStream.check(TokenType::INCREMENT) || tokenStream.check(TokenType::DECREMENT))
            {
                TokenType op = tokenStream.current().type;
                SourceLocation opLocation = tokenStream.current().location;
                tokenStream.advance();
                expr = std::make_unique<UnaryExpNode>(op, std::move(expr), UnaryPosition::POSTFIX, opLocation);
            }
            else if (tokenStream.check(TokenType::LESS) && dynamic_cast<VariableNode*>(expr.get()) &&
                isGenericFunctionCall())
            {
                expr = parseFunctionCall(std::move(expr));
            }
            else if (tokenStream.check(TokenType::LPAREN))
            {
                expr = parseFunctionCall(std::move(expr));
            }
            else if (tokenStream.check(TokenType::DOT))
            {
                expr = parseMemberAccess(std::move(expr));
            }
            else if (tokenStream.check(TokenType::QUESTION_DOT))
            {
                expr = parseMemberAccess(std::move(expr), /*isSafe*/ true);
            }
            else if (tokenStream.check(TokenType::LBRACKET))
            {
                expr = parseIndexAccess(std::move(expr));
            }
            else if (tokenStream.check(TokenType::SCOPE))
            {
                expr = parseScopeResolution(std::move(expr));
            }
            else
            {
                break;
            }

            context.getContextState().growTree(ParserContextState::POSTFIX_WEIGHT, expr->getLocation());
        }

        return expr;
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseFunctionCall(std::unique_ptr<ASTNode> expr)
    {
        std::string funcName;
        bool canCallFunction = false;
        SourceLocation callLocation;

        if (auto varNode = dynamic_cast<VariableNode*>(expr.get()))
        {
            funcName = varNode->getName();
            canCallFunction = true;
            callLocation = varNode->getLocation();
        }

        if (canCallFunction)
        {
            if (funcName == "this")
            {
                if (!context.isInsideConstructorBody())
                {
                    throw ParseException("'this(...)' calls another constructor of the class: it can only be the "
                                         "first statement of a constructor", callLocation);
                }
                context.getContextState().noteThisCall(callLocation);
                std::vector<std::unique_ptr<ASTNode>> arguments = parseArgumentsWithParentheses();
                return std::make_unique<ThisConstructorCallNode>(std::move(arguments), callLocation);
            }

            const std::string importedName = tokenStream.importedName(funcName);
            std::vector<std::string> genericTypeArguments;
            if (tokenStream.check(TokenType::LESS))
            {
                tokenStream.advance();
                genericTypeArguments = parseGenericTypeArguments();
                tokenStream.expectGreaterForGeneric();
            }

            std::vector<std::unique_ptr<ASTNode>> arguments = parseArgumentsWithParentheses();
            // `getClass()` in an instance method is `this.getClass()`.
            if (funcName == constants::stdlib::reflect::GET_CLASS && arguments.empty() && genericTypeArguments.empty() &&
                context.getContextState().isInsideInstanceMember())
            {
                context.noteGetClassCall(callLocation);
            }
            auto call = std::make_unique<FunctionCallNode>(funcName, std::move(arguments), genericTypeArguments,
                                                           tokenStream.current().location);
            call->setImportedName(importedName);
            return call;
        }

        throw ParseException("Invalid function call target", tokenStream.current().location);
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseMemberAccess(std::unique_ptr<ASTNode> object, bool isSafe)
    {
        expectToken(isSafe ? TokenType::QUESTION_DOT : TokenType::DOT);

        if (!tokenStream.check(TokenType::IDENTIFIER))
        {
            throw ParseException(isSafe ? "Expected member name after '?.'" : "Expected member name after '.'",
                                 tokenStream.current().location);
        }

        std::string memberName = std::string(tokenStream.current().stringValue);
        SourceLocation location = tokenStream.current().location;
        tokenStream.advance();

        std::vector<std::string> genericTypeArguments = parseCallTypeArguments();

        if (tokenStream.check(TokenType::LPAREN))
        {
            tokenStream.advance();
            std::vector<std::unique_ptr<ASTNode>> arguments;

            if (!tokenStream.check(TokenType::RPAREN))
            {
                arguments.push_back(context.parseExpression());

                while (tokenStream.check(TokenType::COMMA))
                {
                    tokenStream.advance();
                    arguments.push_back(context.parseExpression());
                }
            }

            expectToken(TokenType::RPAREN);
            if (memberName == constants::stdlib::reflect::GET_CLASS && arguments.empty() && genericTypeArguments.empty())
            {
                context.noteGetClassCall(location);
            }
            return std::make_unique<MethodCallNode>(std::move(object), memberName, std::move(arguments),
                                                    false, genericTypeArguments, location, isSafe);
        }

        return std::make_unique<MemberAccessNode>(std::move(object), memberName, false, location, isSafe);
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseIndexAccess(std::unique_ptr<ASTNode> collection)
    {
        SourceLocation location = tokenStream.current().location;
        expectToken(TokenType::LBRACKET);

        auto index = context.parseExpression();
        expectToken(TokenType::RBRACKET);

        return std::make_unique<IndexAccessNode>(std::move(collection), std::move(index), location);
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseScopeResolution(std::unique_ptr<ASTNode> expr)
    {
        const auto* varNode = dynamic_cast<VariableNode*>(expr.get());
        const std::string typeName = varNode ? tokenStream.importedName(varNode->getName()) : std::string();
        expectToken(TokenType::SCOPE);

        if (!tokenStream.check(TokenType::IDENTIFIER))
        {
            throw ParseException("Expected identifier after '::'", tokenStream.current().location);
        }

        if (varNode)
        {
            auto parts = QualifiedNameParser::parseQualifiedIdentifierChain(tokenStream, typeName);

            // MYT-605: `Lim::MAX < n` is a comparison. Only a `<...>(` that
            // reads as a type-argument list is a generic call (`Cls::m<Num>(x)`),
            // the same lookahead the free-function and `.m<` paths use.
            std::vector<std::string> genericTypeArguments = parseCallTypeArguments();

            if (tokenStream.check(TokenType::LPAREN))
            {
                if (!genericTypeArguments.empty() && parts.size() >= 2)
                {
                    // MYT-610: `A::B::m<X>(...)` calls `m` on `A::B`, like the
                    // non-generic form; only parts[0] and parts[1] used to be
                    // kept, which called `A::B<X>(...)` and dropped `m`.
                    const std::vector<std::string> qualifier(parts.begin(), parts.end() - 1);
                    return parseGenericMethodCall(QualifiedNameParser::buildQualifiedName(qualifier),
                                                  parts.back(), genericTypeArguments);
                }
                else
                {
                    std::string fullName = QualifiedNameParser::buildQualifiedName(parts);
                    std::vector<std::unique_ptr<ASTNode>> arguments = parseArgumentsWithParentheses();
                    return std::make_unique<FunctionCallNode>(fullName, std::move(arguments),
                                                              tokenStream.current().location);
                }
            }
            else
            {
                std::string fullName = QualifiedNameParser::buildQualifiedName(parts);
                auto qualifiedVarLocation = varNode->getLocation();
                return std::make_unique<VariableNode>(fullName, qualifiedVarLocation);
            }
        }

        throw ParseException("Invalid scope resolution target", tokenStream.current().location);
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseGenericMethodCall(
        const std::string& className,
        const std::string& methodName,
        const std::vector<std::string>& typeArgs)
    {
        expectToken(TokenType::LPAREN);
        std::vector<std::unique_ptr<ASTNode>> arguments;

        if (!tokenStream.check(TokenType::RPAREN))
        {
            arguments.push_back(context.parseExpression());

            while (tokenStream.check(TokenType::COMMA))
            {
                tokenStream.advance();
                arguments.push_back(context.parseExpression());
            }
        }

        expectToken(TokenType::RPAREN);

        auto classNodeLocation = tokenStream.current().location;
        auto classNode = std::make_unique<VariableNode>(className, classNodeLocation);
        return std::make_unique<MethodCallNode>(std::move(classNode), methodName, std::move(arguments),
                                                true, typeArgs, classNodeLocation);
    }

    bool ExpressionParser::isPostfixOperator(TokenType type) const noexcept
    {
        switch (type)
        {
        case TokenType::INCREMENT:
        case TokenType::DECREMENT:
        case TokenType::LPAREN:
        case TokenType::DOT:
        case TokenType::LBRACKET:
        case TokenType::SCOPE:
            return true;
        default:
            return false;
        }
    }

    std::vector<std::string> ExpressionParser::parseCallTypeArguments()
    {
        if (!isGenericFunctionCall())
        {
            return {};
        }
        tokenStream.advance();
        std::vector<std::string> typeArguments = parseGenericTypeArguments();
        tokenStream.expectGreaterForGeneric();
        return typeArguments;
    }

    bool ExpressionParser::isGenericFunctionCall()
    {
        if (!tokenStream.check(TokenType::LESS))
        {
            return false;
        }

        try
        {
            // A `>>` closing more lists than are open is a shift
            // (`f < A >> (y)`), not the end of the type arguments; an unclosed
            // `Name[` is a broken list the type-argument parser reports.
            const TypeArgsScan args = scanTypeArgumentList(tokenStream, 0);
            if (args.end == TypeArgsEnd::Closed)
            {
                return tokenStream.peekAhead(args.after).type == TokenType::LPAREN;
            }
            return args.end == TypeArgsEnd::Unclosed;
        }
        catch (...)
        {
            return false;
        }
    }

    bool ExpressionParser::isTypePatternStart() const
    {
        const Token& first = tokenStream.current();
        const bool primitive = isPrimitiveTypeKeyword(first.type);
        // Classes and type parameters start with an upper-case letter.
        if (!primitive && !(first.type == TokenType::IDENTIFIER && !first.stringValue.empty() &&
                            std::isupper(static_cast<unsigned char>(first.stringValue[0]))))
        {
            return false;
        }
        const TypeScan type = scanType(tokenStream, first.type, 1);
        if (!type.isType || type.after == 0)
        {
            return false;
        }
        const bool nullable = tokenStream.peekAhead(type.after).type == TokenType::QUESTION;
        const size_t end = type.after + (nullable ? 1 : 0);
        const TokenType next = tokenStream.peekAhead(end).type;
        if (next == TokenType::IDENTIFIER)
        {
            // `case A ? b : c ->` is a conditional.
            return !nullable || tokenStream.peekAhead(end + 1).type == TokenType::ARROW;
        }
        // No name follows: the pattern parser says so. `case LIMIT ->` is a value.
        return next == TokenType::ARROW && (primitive || nullable || type.unambiguous);
    }

    // ============================================================
    // Primary / literals (absorbed from LiteralParser)
    // ============================================================

    std::unique_ptr<ASTNode> ExpressionParser::parsePrimary()
    {
        switch (tokenStream.current().type)
        {
        case TokenType::INT_NUMBER:
            return parseIntegerLiteral();
        case TokenType::FLOAT_NUMBER:
            return parseFloatLiteral();
        case TokenType::STRING_LITERAL:
            return parseStringLiteral();
        case TokenType::TRUE:
        case TokenType::FALSE:
            return parseBooleanLiteral();
        case TokenType::NULL_LITERAL:
            return parseNullLiteral();
        case TokenType::IDENTIFIER:
            return parseIdentifier();
        case TokenType::LPAREN:
            return parseParenthesizedExpression();
        case TokenType::NEW:
            return context.parseNewExpression();
        case TokenType::LBRACKET:
            return parseArrayLiteral();
        case TokenType::SUPER:
            return parseSuperExpression();
        case TokenType::INTERP_STRING_BEGIN:
            return parseInterpolatedStringExpression();
        default:
            throw ParseException("Unexpected token in primary expression", tokenStream.current().location);
        }
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseArrayLiteral()
    {
        SourceLocation location = tokenStream.current().location;
        expectToken(TokenType::LBRACKET);

        std::vector<std::unique_ptr<ASTNode>> elements;

        if (tokenStream.check(TokenType::RBRACKET))
        {
            tokenStream.advance();
            return std::make_unique<ArrayLiteralNode>(std::move(elements), location);
        }

        elements.push_back(context.parseExpression());

        while (tryConsumeToken(TokenType::COMMA))
        {
            elements.push_back(context.parseExpression());
        }

        expectToken(TokenType::RBRACKET);
        return std::make_unique<ArrayLiteralNode>(std::move(elements), location);
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseIntegerLiteral()
    {
        int64_t value = tokenStream.current().intValue;
        auto intLocation = tokenStream.current().location;
        tokenStream.advance();
        return std::make_unique<IntegerNode>(value, intLocation);
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseFloatLiteral()
    {
        double value = tokenStream.current().floatValue;
        auto floatLocation = tokenStream.current().location;
        tokenStream.advance();
        return std::make_unique<FloatNode>(value, floatLocation);
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseStringLiteral()
    {
        std::string value = std::string(tokenStream.current().stringValue);
        auto stringLocation = tokenStream.current().location;
        tokenStream.advance();
        return std::make_unique<StringNode>(value, stringLocation);
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseBooleanLiteral()
    {
        bool value = (tokenStream.current().type == TokenType::TRUE);
        auto boolLocation = tokenStream.current().location;
        tokenStream.advance();
        return std::make_unique<BoolNode>(value, boolLocation);
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseNullLiteral()
    {
        auto nullLocation = tokenStream.current().location;
        tokenStream.advance();
        return std::make_unique<NullNode>(nullLocation);
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseIdentifier()
    {
        std::string name = std::string(tokenStream.current().stringValue);
        auto identifierLocation = tokenStream.current().location;
        tokenStream.advance();
        return std::make_unique<VariableNode>(name, identifierLocation);
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseParenthesizedExpression()
    {
        expectToken(TokenType::LPAREN);
        auto expr = context.parseExpression();
        expectToken(TokenType::RPAREN);
        return expr;
    }

    std::unique_ptr<ASTNode> ExpressionParser::parseSuperExpression()
    {
        SourceLocation superLocation = tokenStream.current().location;
        expectToken(TokenType::SUPER);

        if (tokenStream.check(TokenType::LPAREN))
        {
            if (context.isInsideConstructorBody())
            {
                throw ParseException(
                    "super() constructor calls are not allowed inside constructor bodies. "
                    "Use the constructor initializer list syntax instead: constructor(...) : super(...) { }",
                    superLocation);
            }

            std::vector<std::unique_ptr<ASTNode>> arguments = parseArgumentsWithParentheses();

            return std::make_unique<SuperConstructorCallNode>(
                std::move(arguments), superLocation);
        }
        else if (tokenStream.check(TokenType::DOT))
        {
            tokenStream.advance();

            if (tokenStream.current().type != TokenType::IDENTIFIER)
            {
                throw ParseException("Expected member name after 'super.'",
                                     tokenStream.current().location);
            }

            std::string memberName = std::string(tokenStream.current().stringValue);
            tokenStream.advance();

            std::vector<std::string> genericTypeArguments = parseCallTypeArguments();

            if (tokenStream.check(TokenType::LPAREN))
            {
                std::vector<std::unique_ptr<ASTNode>> arguments = parseArgumentsWithParentheses();
                if (memberName == constants::stdlib::reflect::GET_CLASS && arguments.empty() &&
                    genericTypeArguments.empty())
                {
                    context.noteGetClassCall(superLocation);
                }

                return std::make_unique<SuperMethodCallNode>(
                    memberName, std::move(arguments), superLocation, std::move(genericTypeArguments));
            }
            else
            {
                return std::make_unique<SuperMemberAccessNode>(
                    memberName, superLocation);
            }
        }
        else
        {
            throw ParseException("Expected '(' or '.' after 'super'",
                                 tokenStream.current().location);
        }
    }

    // `$"{a} {b}"` is parsed as `"" + a + " " + b`: the string in front makes
    // each `+` a join, whatever the parts are (two numbers, a null box).
    std::unique_ptr<ASTNode> ExpressionParser::parseInterpolatedStringExpression()
    {
        const SourceLocation location = tokenStream.current().location;
        const auto text = [&](std::string_view value)
        {
            return std::make_unique<StringNode>(std::string(value), location);
        };
        std::unique_ptr<ASTNode> result = text(tokenStream.current().stringValue);
        const auto join = [&](std::unique_ptr<ASTNode> part)
        {
            context.getContextState().growTree(ParserContextState::EXPRESSION_WEIGHT, tokenStream.current().location);
            result = std::make_unique<BinaryExpNode>(std::move(result), TokenType::PLUS, std::move(part), location);
        };

        tokenStream.advance();
        join(context.parseExpression());

        while (tokenStream.check(TokenType::INTERP_STRING_MIDDLE))
        {
            if (!tokenStream.current().stringValue.empty())
            {
                join(text(tokenStream.current().stringValue));
            }
            tokenStream.advance();
            join(context.parseExpression());
        }

        if (!tokenStream.check(TokenType::INTERP_STRING_END))
        {
            throw ParseException("Expected end of interpolated string",
                                 tokenStream.current().location);
        }
        if (!tokenStream.current().stringValue.empty())
        {
            join(text(tokenStream.current().stringValue));
        }
        tokenStream.advance();
        return result;
    }

    // ============================================================
    // Argument lists (absorbed from ArgumentParser)
    // ============================================================

    std::vector<std::unique_ptr<ASTNode>> ExpressionParser::parseArguments()
    {
        std::vector<std::unique_ptr<ASTNode>> arguments;

        if (!tokenStream.check(TokenType::RPAREN))
        {
            arguments.push_back(context.parseExpression());

            while (tryConsumeToken(TokenType::COMMA))
            {
                arguments.push_back(context.parseExpression());
            }
        }

        return arguments;
    }

    std::vector<std::unique_ptr<ASTNode>> ExpressionParser::parseArgumentsWithParentheses()
    {
        expectToken(TokenType::LPAREN);
        auto arguments = parseArguments();
        expectToken(TokenType::RPAREN);
        return arguments;
    }

    std::vector<std::string> ExpressionParser::parseGenericTypeArguments()
    {
        std::vector<std::string> typeArgs;

        typeArgs.push_back(parseGenericTypeArgument());

        // MYT-600: after a nested list closed with a split `>>`, the pending '>'
        // closes this list first; the ',' belongs to the enclosing list.
        while (tokenStream.checkInGenericList(TokenType::COMMA))
        {
            tokenStream.advance();
            typeArgs.push_back(parseGenericTypeArgument());
        }

        return typeArgs;
    }

    std::string ExpressionParser::parseGenericTypeArgument()
    {
        std::string typeArg;

        if (tokenStream.check(TokenType::IDENTIFIER))
        {
            typeArg = tokenStream.typeName();
            tokenStream.advance();

            if (tokenStream.check(TokenType::LESS))
            {
                typeArg += "<";
                tokenStream.advance();

                auto nestedArgs = parseGenericTypeArguments();
                for (size_t i = 0; i < nestedArgs.size(); ++i)
                {
                    if (i > 0) typeArg += ",";
                    typeArg += nestedArgs[i];
                }

                tokenStream.expectGreaterForGeneric();
                typeArg += ">";
            }
        }
        else if (!tryAppendPrimitiveArrayElement(typeArg))
        {
            throw ParseException("Expected type argument", tokenStream.current().location);
        }

        // MYT-600: array type arguments (`f<Num[]>`, `f<int[][]>`). A pending
        // '>' from a split `>>` closes the list first, so in `f<Bx<Bx<Num>>[]>`
        // the `[]` belongs to the outer `Bx`.
        while (tokenStream.checkInGenericList(TokenType::LBRACKET) ||
               (tokenStream.checkInGenericList(TokenType::QUESTION) && isEmptyBracketsAt(tokenStream, 1)))
        {
            if (tokenStream.check(TokenType::QUESTION))
            {
                tokenStream.advance();
                typeArg += "?";
            }
            ParserUtils::appendArraySuffix(tokenStream, typeArg);
        }

        // A nullable type argument, as in a declared type: `f<Apple?>(null)`.
        if (tokenStream.checkInGenericList(TokenType::QUESTION))
        {
            tokenStream.advance();
            typeArg += "?";
        }

        return typeArg;
    }

    bool ExpressionParser::tryAppendPrimitiveArrayElement(std::string& typeArg)
    {
        // `int[]` is an object and a valid type argument; a bare `int` throws
        // the shared "cannot be used as generic type argument" error.
        switch (tokenStream.current().type)
        {
        case TokenType::INT:
            ParserUtils::appendPrimitiveArrayElement(tokenStream, typeArg, "int", "Int");
            return true;
        case TokenType::FLOAT:
            ParserUtils::appendPrimitiveArrayElement(tokenStream, typeArg, "float", "Float");
            return true;
        case TokenType::BOOL:
            ParserUtils::appendPrimitiveArrayElement(tokenStream, typeArg, "bool", "Bool");
            return true;
        case TokenType::STRING_TYPE:
            ParserUtils::appendPrimitiveArrayElement(tokenStream, typeArg, "string", "String");
            return true;
        default:
            return false;
        }
    }

    // ============================================================
    // Lambda detection
    // ============================================================

    bool ExpressionParser::isLambdaStart() const
    {
        if (tokenStream.current().type == TokenType::IDENTIFIER)
        {
            if (!tokenStream.isAtEnd() && tokenStream.peek().type == TokenType::ARROW)
            {
                return true;
            }
        }

        if (tokenStream.current().type == TokenType::LPAREN)
        {
            Token next = tokenStream.peek();
            if (next.type == TokenType::RPAREN)
            {
                return true;
            }

            if (next.type == TokenType::IDENTIFIER)
            {
                return isLikelyLambdaParameterList();
            }

            return false;
        }

        return false;
    }

    bool ExpressionParser::isLikelyLambdaParameterList() const
    {
        Token token1 = tokenStream.peek();
        if (token1.type != TokenType::IDENTIFIER)
        {
            return false;
        }

        if (tokenStream.isAtEnd())
        {
            return false;
        }

        try
        {
            Token token2 = tokenStream.peekAhead(2);

            if (token2.type == TokenType::COMMA)
            {
                return true;
            }

            if (token2.type == TokenType::COLON)
            {
                return true;
            }

            if (token2.type == TokenType::RPAREN)
            {
                Token token3 = tokenStream.peekAhead(3);
                if (token3.type == TokenType::ARROW)
                {
                    return true;
                }
            }

            return false;
        }
        catch (...)
        {
            return false;
        }
    }

    // ============================================================
    // Assignment helpers (originals)
    // ============================================================

    std::unique_ptr<ASTNode> ExpressionParser::handleMemberAssignment(
        MemberAccessNode* memberAccessNode,
        TokenType opType,
        std::unique_ptr<ASTNode> rightExpr,
        const SourceLocation& location)
    {
        bool isSafe = memberAccessNode->getIsSafe();

        if (opType == TokenType::ASSIGN)
        {
            return std::make_unique<MemberAssignmentNode>(
                memberAccessNode->getObjectShared(),
                memberAccessNode->getMemberName(),
                std::move(rightExpr),
                location,
                isSafe);
        }
        else
        {
            // MYT-374: compound assignment means `obj?.field = obj?.field op x`.
            // The read half would be a nullable value (the safe access can yield
            // null), and null-safety forbids it in arithmetic — so a safe receiver
            // is not supported with compound assignment. Reject it clearly instead
            // of emitting a confusing nullable-operand error.
            if (isSafe)
            {
                throw ParseException(
                    "Safe navigation '?.' is not supported as a compound-assignment target. "
                    "Narrow the receiver with an if-check, or use a plain '?.field = ...' assignment.",
                    location);
            }

            return MemberAssignmentNode::compound(
                memberAccessNode->getObjectShared(),
                memberAccessNode->getMemberName(),
                ParserUtils::compoundToBinaryOperator(opType),
                std::move(rightExpr),
                location);
        }
    }

    std::unique_ptr<ASTNode> ExpressionParser::handleSuperMemberAssignment(
        SuperMemberAccessNode* superMemberAccessNode,
        TokenType opType,
        std::unique_ptr<ASTNode> rightExpr,
        const SourceLocation& location)
    {
        if (opType == TokenType::ASSIGN)
        {
            return std::make_unique<SuperMemberAssignmentNode>(
                superMemberAccessNode->getMemberName(),
                std::move(rightExpr),
                location);
        }
        else
        {
            TokenType binaryOp = ParserUtils::compoundToBinaryOperator(opType);

            auto readNode = std::make_unique<SuperMemberAccessNode>(
                superMemberAccessNode->getMemberName(), location);

            auto expandedRight = std::make_unique<BinaryExpNode>(
                std::move(readNode), binaryOp, std::move(rightExpr), location);

            return std::make_unique<SuperMemberAssignmentNode>(
                superMemberAccessNode->getMemberName(),
                std::move(expandedRight),
                location);
        }
    }

    std::unique_ptr<ASTNode> ExpressionParser::handleIndexAssignment(
        IndexAccessNode* indexAccessNode,
        TokenType opType,
        std::unique_ptr<ASTNode> rightExpr,
        const SourceLocation& location)
    {
        if (opType == TokenType::ASSIGN)
        {
            return std::make_unique<IndexAssignmentNode>(
                indexAccessNode->getCollectionShared(),
                indexAccessNode->getIndexShared(),
                std::move(rightExpr),
                location);
        }
        else
        {
            return IndexAssignmentNode::compound(
                indexAccessNode->getCollectionShared(),
                indexAccessNode->getIndexShared(),
                ParserUtils::compoundToBinaryOperator(opType),
                std::move(rightExpr),
                location);
        }
    }

    std::unique_ptr<ASTNode> ExpressionParser::handleVariableAssignment(
        VariableNode* variableNode,
        TokenType opType,
        std::unique_ptr<ASTNode> rightExpr,
        const SourceLocation& location)
    {
        if (opType == TokenType::ASSIGN)
        {
            return std::make_unique<AssignmentNode>(variableNode->getName(),
                                                    std::move(rightExpr),
                                                    ValueType::VOID, "",
                                                    false, false,
                                                    location);
        }
        else
        {
            TokenType binaryOp = ParserUtils::compoundToBinaryOperator(opType);

            auto leftVar = std::make_unique<VariableNode>(variableNode->getName(), location);
            auto expandedRight = std::make_unique<BinaryExpNode>(std::move(leftVar), binaryOp, std::move(rightExpr),
                                                                 location);

            return std::make_unique<AssignmentNode>(variableNode->getName(),
                                                    std::move(expandedRight),
                                                    ValueType::VOID, "",
                                                    false, false,
                                                    location);
        }
    }
}
