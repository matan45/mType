#include "Lexer.hpp"
#include <cstddef>
#include <cctype>
#include <string_view>
#include "TokenFactory.hpp"

// Two-character operators written with whitespace inside: `= =`, `x + +;`.
namespace lexer
{
    bool Lexer::operandStartsAt(size_t position) const
    {
        while (position < input.length() && std::isspace(static_cast<unsigned char>(input[position])))
        {
            position++;
        }
        if (position >= input.length())
        {
            return false;
        }
        const char next = input[position];
        return std::isalnum(static_cast<unsigned char>(next)) ||
               std::string_view("_($\"+-!~").find(next) != std::string_view::npos;
    }

    Token Lexer::tryParseSpacedOperator()
    {
        errors::SourceLocation location = locationTracker->getCurrentLocation();

        if (pos >= input.length())
        {
            return TokenFactory::createEndToken(location);
        }

        char firstChar = input[pos];
        size_t tempPos = pos + 1;

        while (tempPos < input.length() && std::isspace(input[tempPos]))
        {
            tempPos++;
        }

        if (tempPos >= input.length())
        {
            return TokenFactory::createEndToken(location);
        }

        char secondChar = input[tempPos];

        // SAFETY: direct character comparison avoids temporary buffer allocation
        // and eliminates any potential string_view lifetime issues.
        for (const auto& op : TWO_CHAR_OPERATORS)
        {
            if (op.symbol.length() == 2 &&
                op.symbol[0] == firstChar &&
                op.symbol[1] == secondChar)
            {
                const bool isStep = op.type == TokenType::INCREMENT || op.type == TokenType::DECREMENT;
                if (isStep && operandStartsAt(tempPos + 1))
                {
                    break;  // `a - -1`, `a + ++b`: two operators
                }
                advanceMultiple(tempPos + 1 - pos);
                return TokenFactory::createOperatorToken(op.type, op.symbol, location);
            }
        }

        return TokenFactory::createEndToken(location);
    }
}
