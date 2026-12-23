#include "JsonParser.hpp"
#include "JsonError.hpp"
#include <cstddef>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <cstdlib>

namespace json
{
    JsonParser::JsonParser(const std::string& input)
        : input(input), pos(0)
    {
    }

    std::shared_ptr<JsonValue> JsonParser::parse(const std::string& jsonString)
    {
        JsonParser parser(jsonString);
        parser.skipWhitespace();

        if (parser.isAtEnd())
            parser.error("Empty JSON input");

        auto result = parser.parseValue();
        parser.skipWhitespace();

        if (!parser.isAtEnd())
            parser.error("Unexpected characters after JSON value");

        return result;
    }

    std::shared_ptr<JsonValue> JsonParser::parseValue()
    {
        skipWhitespace();
        if (isAtEnd())
            error("Unexpected end of input");

        char c = peek();
        switch (c)
        {
            case '{': return parseObject();
            case '[': return parseArray();
            case '"': return parseString();
            case 't': case 'f': case 'n': return parseLiteral();
            default:
                if (c == '-' || (c >= '0' && c <= '9'))
                    return parseNumber();
                error("Unexpected character: '" + std::string(1, c) + "'");
        }
    }

    std::shared_ptr<JsonValue> JsonParser::parseObject()
    {
        enterLevel();
        expect('{');
        auto obj = JsonValue::object();
        skipWhitespace();

        if (peek() == '}')
        {
            advance();
            --depth;
            return obj;
        }

        while (true)
        {
            skipWhitespace();
            if (peek() != '"')
                error("Expected string key in object");

            std::string key = parseRawString();
            skipWhitespace();
            expect(':');
            auto value = parseValue();
            obj->setProperty(std::move(key), std::move(value));

            skipWhitespace();
            if (peek() == '}')
            {
                advance();
                --depth;
                return obj;
            }
            expect(',');
        }
    }

    std::shared_ptr<JsonValue> JsonParser::parseArray()
    {
        enterLevel();
        expect('[');
        auto arr = JsonValue::array();
        skipWhitespace();

        if (peek() == ']')
        {
            advance();
            --depth;
            return arr;
        }

        while (true)
        {
            auto value = parseValue();
            arr->addToArray(std::move(value));

            skipWhitespace();
            if (peek() == ']')
            {
                advance();
                --depth;
                return arr;
            }
            expect(',');
        }
    }

    std::shared_ptr<JsonValue> JsonParser::parseString()
    {
        return JsonValue::string(parseRawString());
    }

    std::shared_ptr<JsonValue> JsonParser::parseNumber()
    {
        size_t start = pos;
        bool isFloat = false;

        if (peek() == '-') advance();

        if (peek() == '0')
        {
            advance();
        }
        else if (peek() >= '1' && peek() <= '9')
        {
            while (!isAtEnd() && peek() >= '0' && peek() <= '9')
                advance();
        }
        else
        {
            error("Invalid number");
        }

        if (!isAtEnd() && peek() == '.')
        {
            isFloat = true;
            advance();
            if (isAtEnd() || peek() < '0' || peek() > '9')
                error("Invalid number: expected digit after decimal point");
            while (!isAtEnd() && peek() >= '0' && peek() <= '9')
                advance();
        }

        if (!isAtEnd() && (peek() == 'e' || peek() == 'E'))
        {
            isFloat = true;
            advance();
            if (!isAtEnd() && (peek() == '+' || peek() == '-'))
                advance();
            if (isAtEnd() || peek() < '0' || peek() > '9')
                error("Invalid number: expected digit in exponent");
            while (!isAtEnd() && peek() >= '0' && peek() <= '9')
                advance();
        }

        std::string numStr = input.substr(start, pos - start);

        if (isFloat)
            return JsonValue::floating(toDouble(numStr));

        try
        {
            int64_t val = std::stoll(numStr);
            return JsonValue::integer(val);
        }
        catch (const std::out_of_range&)
        {
            return JsonValue::floating(toDouble(numStr));
        }
    }

    double JsonParser::toDouble(const std::string& number) const
    {
        const double parsed = std::strtod(number.c_str(), nullptr);
        if (std::isinf(parsed)) error("Number too large");
        return parsed;
    }

    std::shared_ptr<JsonValue> JsonParser::parseLiteral()
    {
        if (input.compare(pos, 4, "true") == 0)
        {
            pos += 4;
            return JsonValue::boolean(true);
        }
        if (input.compare(pos, 5, "false") == 0)
        {
            pos += 5;
            return JsonValue::boolean(false);
        }
        if (input.compare(pos, 4, "null") == 0)
        {
            pos += 4;
            return JsonValue::null();
        }
        error("Invalid literal");
    }

    std::string JsonParser::parseRawString()
    {
        expect('"');
        // Most strings have no escape: one copy, no growing.
        const size_t plainEnd = std::min(input.find_first_of("\"\\", pos), input.size());
        std::string result = input.substr(pos, plainEnd - pos);
        pos = plainEnd;

        while (!isAtEnd())
        {
            char c = advance();
            if (c == '"')
                return result;
            if (c == '\\')
            {
                parseEscapeSequence(result);
            }
            else
            {
                result += c;
            }
        }
        error("Unterminated string");
    }

    namespace
    {
        constexpr bool isHighSurrogate(char32_t unit) { return unit >= 0xD800 && unit <= 0xDBFF; }
        constexpr bool isLowSurrogate(char32_t unit) { return unit >= 0xDC00 && unit <= 0xDFFF; }

        void appendUtf8(std::string& out, char32_t codePoint)
        {
            if (codePoint < 0x80)
            {
                out += static_cast<char>(codePoint);
                return;
            }
            const auto continuation = [&](int shift)
            {
                out += static_cast<char>(0x80 | ((codePoint >> shift) & 0x3F));
            };
            if (codePoint < 0x800)
            {
                out += static_cast<char>(0xC0 | (codePoint >> 6));
            }
            else if (codePoint < 0x10000)
            {
                out += static_cast<char>(0xE0 | (codePoint >> 12));
                continuation(6);
            }
            else
            {
                out += static_cast<char>(0xF0 | (codePoint >> 18));
                continuation(12);
                continuation(6);
            }
            continuation(0);
        }
    }

    unsigned JsonParser::parseHexUnit()
    {
        if (pos + 4 > input.size())
            error("Invalid unicode escape");
        const std::string hex = input.substr(pos, 4);
        if (hex.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)
            error("Invalid unicode escape");
        pos += 4;
        return static_cast<unsigned>(std::stoul(hex, nullptr, 16));
    }

    char32_t JsonParser::parseUnicodeEscape()
    {
        const char32_t first = parseHexUnit();
        if (isLowSurrogate(first))
            error("Invalid unicode escape: low surrogate without a high surrogate before it");
        if (!isHighSurrogate(first))
            return first;
        if (input.compare(pos, 2, "\\u") != 0)
            error("Invalid unicode escape: high surrogate without a low surrogate after it");
        pos += 2;
        const char32_t second = parseHexUnit();
        if (!isLowSurrogate(second))
            error("Invalid unicode escape: high surrogate without a low surrogate after it");
        return 0x10000 + ((first - 0xD800) << 10) + (second - 0xDC00);
    }

    void JsonParser::parseEscapeSequence(std::string& out)
    {
        if (isAtEnd())
            error("Unexpected end of input in escape sequence");

        char c = advance();
        switch (c)
        {
            case '"':
            case '\\':
            case '/':  out += c; break;
            case 'b':  out += '\b'; break;
            case 'f':  out += '\f'; break;
            case 'n':  out += '\n'; break;
            case 'r':  out += '\r'; break;
            case 't':  out += '\t'; break;
            case 'u':  appendUtf8(out, parseUnicodeEscape()); break;
            default:
                error("Invalid escape sequence: \\" + std::string(1, c));
        }
    }

    void JsonParser::enterLevel()
    {
        if (++depth > MAX_DEPTH)
            error("Nested deeper than " + std::to_string(MAX_DEPTH) + " levels");
    }

    void JsonParser::skipWhitespace()
    {
        while (!isAtEnd())
        {
            char c = peek();
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
                advance();
            else
                break;
        }
    }

    char JsonParser::peek() const
    {
        if (isAtEnd()) return '\0';
        return input[pos];
    }

    char JsonParser::advance()
    {
        if (isAtEnd())
            error("Unexpected end of input");
        return input[pos++];
    }

    void JsonParser::expect(char c)
    {
        skipWhitespace();
        if (isAtEnd())
            error("Expected '" + std::string(1, c) + "' but reached end of input");
        if (peek() != c)
            error("Expected '" + std::string(1, c) + "' but found '" + std::string(1, peek()) + "'");
        advance();
    }

    bool JsonParser::isAtEnd() const
    {
        return pos >= input.size();
    }

    void JsonParser::error(const std::string& message) const
    {
        throw JsonError("JSON parse error at position " +
                                 std::to_string(pos) + ": " + message);
    }
}
