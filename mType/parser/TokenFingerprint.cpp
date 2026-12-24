#include "TokenFingerprint.hpp"
#include <bit>

namespace parser
{
    using token::TokenType;

    namespace
    {
        // Numbers of their own: a new TokenType would renumber the others.
        // Keywords and operators are told apart by their text.
        enum Kind : uint8_t
        {
            Word = 1,
            Integer = 2,
            Float = 3,
            String = 4,
            InterpolationBegin = 5,
            InterpolationMiddle = 6,
            InterpolationEnd = 7
        };

        Kind textKind(TokenType type) noexcept
        {
            switch (type)
            {
            case TokenType::STRING_LITERAL:       return String;
            case TokenType::INTERP_STRING_BEGIN:  return InterpolationBegin;
            case TokenType::INTERP_STRING_MIDDLE: return InterpolationMiddle;
            case TokenType::INTERP_STRING_END:    return InterpolationEnd;
            default:                              return Word;
            }
        }
    }

    void TokenFingerprint::add(const token::Token& token) noexcept
    {
        // A number token has its value and no text.
        if (token.type == TokenType::INT_NUMBER)
        {
            addNumber(Integer, static_cast<uint64_t>(token.intValue));
        }
        else if (token.type == TokenType::FLOAT_NUMBER)
        {
            addNumber(Float, std::bit_cast<uint64_t>(token.floatValue));
        }
        else if (token.type == TokenType::RIGHT_SHIFT)
        {
            // `Box<Box<int>>` and `Box<Box<int> >` differ in white space only.
            addText(Word, ">");
            addText(Word, ">");
        }
        else
        {
            addText(textKind(token.type), token.stringValue);
        }
    }

    void TokenFingerprint::addName(std::string_view name) noexcept
    {
        addText(Word, name);
    }

    void TokenFingerprint::addText(uint8_t kind, std::string_view text) noexcept
    {
        mix(kind);
        mix(text.size());
        for (const char c : text) mix(static_cast<unsigned char>(c));
    }

    void TokenFingerprint::addNumber(uint8_t kind, uint64_t bits) noexcept
    {
        mix(kind);
        for (int shift = 0; shift < 64; shift += 8) mix((bits >> shift) & 0xFF);
    }
}
