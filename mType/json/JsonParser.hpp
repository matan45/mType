#pragma once
#include "JsonValue.hpp"
#include <cstddef>
#include <string>

namespace json
{
    class JsonParser
    {
    public:
        static std::shared_ptr<JsonValue> parse(const std::string& jsonString);

    private:
        const std::string& input;  // parse()'s argument, which outlives the parser
        size_t pos;
        // Arrays and objects open at `pos`. Each level is a native call.
        size_t depth = 0;
        static constexpr size_t MAX_DEPTH = 1000;

        explicit JsonParser(const std::string& input);

        std::shared_ptr<JsonValue> parseValue();
        std::shared_ptr<JsonValue> parseObject();
        std::shared_ptr<JsonValue> parseArray();
        std::shared_ptr<JsonValue> parseString();
        std::shared_ptr<JsonValue> parseNumber();
        double toDouble(const std::string& number) const;
        std::shared_ptr<JsonValue> parseLiteral();

        void enterLevel();
        void skipWhitespace();
        char peek() const;
        char advance();
        void expect(char c);
        std::string parseRawString();
        // Appends what the escape after the backslash stands for, in UTF-8.
        void parseEscapeSequence(std::string& out);
        // The code point of \uXXXX, or of two of them that form a surrogate
        // pair; `pos` is after the first \u.
        char32_t parseUnicodeEscape();
        unsigned parseHexUnit();
        bool isAtEnd() const;

        [[noreturn]] void error(const std::string& message) const;
    };
}
