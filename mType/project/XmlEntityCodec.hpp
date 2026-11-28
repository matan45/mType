#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace project
{
    // MYT-469: XML 1.0 entity handling for .mtproj / .mtworkspace values.
    // decode() is strict: a bare '&', an unknown entity, or a malformed or
    // non-XML-Char character reference throws std::runtime_error with a
    // context-free reason (the caller adds attribute/element/line context).
    class XmlEntityCodec
    {
    public:
        static std::string decode(std::string_view raw);

        // Escapes & < > " ' so the result is safe in both attribute values
        // (either quote style) and element text.
        static std::string escape(std::string_view text);

    private:
        // Decodes the reference starting at raw[amp] == '&' into out and
        // returns the index just past its terminating ';'.
        static size_t decodeReference(std::string_view raw, size_t amp, std::string& out);

        // Returns '\0' when name is not one of the five predefined entities.
        static char namedEntityChar(std::string_view name);

        // body is the text between '&' and ';' and starts with '#'.
        static uint32_t parseCharRef(std::string_view body);

        // Returns -1 when c is not a digit of the requested base.
        static int digitValue(unsigned char c, bool hex);

        static bool isXmlChar(uint32_t codePoint);

        static void appendUtf8(uint32_t codePoint, std::string& out);
    };
}
