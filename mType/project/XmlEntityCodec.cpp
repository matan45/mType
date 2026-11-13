#include "XmlEntityCodec.hpp"
#include <stdexcept>

namespace project
{
    namespace
    {
        constexpr uint32_t MAX_CODE_POINT = 0x10FFFF;

        struct NamedEntity
        {
            std::string_view name;
            char value;
        };

        // The five entities XML 1.0 predefines; names are case-sensitive.
        constexpr NamedEntity NAMED_ENTITIES[] = {
            {"amp", '&'},
            {"lt", '<'},
            {"gt", '>'},
            {"quot", '"'},
            {"apos", '\''},
        };

        // A reference name never contains these, so scanning stops at them
        // and a bare '&' is reported instead of swallowing the rest of a value.
        bool endsReferenceScan(char c)
        {
            return c == ';' || c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '&' || c == '<';
        }

        std::runtime_error characterReferenceError(std::string_view body, const char* reason)
        {
            return std::runtime_error("character reference '&" + std::string(body) + ";' " + reason);
        }
    }

    std::string XmlEntityCodec::decode(std::string_view raw)
    {
        std::string out;
        out.reserve(raw.size());

        size_t i = 0;
        while (i < raw.size())
        {
            if (raw[i] != '&')
            {
                out += raw[i];
                ++i;
                continue;
            }
            i = decodeReference(raw, i, out);
        }

        return out;
    }

    std::string XmlEntityCodec::escape(std::string_view text)
    {
        std::string result;
        result.reserve(text.size());
        for (char c : text)
        {
            switch (c)
            {
                case '&':  result += "&amp;";  break;
                case '<':  result += "&lt;";   break;
                case '>':  result += "&gt;";   break;
                case '"':  result += "&quot;"; break;
                case '\'': result += "&apos;"; break;
                default:   result += c;        break;
            }
        }
        return result;
    }

    size_t XmlEntityCodec::decodeReference(std::string_view raw, size_t amp, std::string& out)
    {
        size_t end = amp + 1;
        while (end < raw.size() && !endsReferenceScan(raw[end]))
        {
            ++end;
        }

        const std::string_view body = raw.substr(amp + 1, end - amp - 1);
        if (end >= raw.size() || raw[end] != ';')
        {
            if (body.empty())
            {
                throw std::runtime_error("bare '&' (write it as '&amp;')");
            }
            throw std::runtime_error("entity reference '&" + std::string(body) + "' is missing ';'");
        }

        if (body.empty())
        {
            throw std::runtime_error("empty entity reference '&;'");
        }

        if (body[0] == '#')
        {
            appendUtf8(parseCharRef(body), out);
        }
        else
        {
            const char decoded = namedEntityChar(body);
            if (decoded == '\0')
            {
                throw std::runtime_error("unknown entity '&" + std::string(body) + ";'");
            }
            out += decoded;
        }

        return end + 1;
    }

    char XmlEntityCodec::namedEntityChar(std::string_view name)
    {
        for (const auto& entity : NAMED_ENTITIES)
        {
            if (entity.name == name)
            {
                return entity.value;
            }
        }
        return '\0';
    }

    uint32_t XmlEntityCodec::parseCharRef(std::string_view body)
    {
        // XML allows only a lowercase 'x' marker; "&#X26;" falls through to the
        // decimal branch and is rejected at the 'X'.
        const bool hex = body.size() > 1 && body[1] == 'x';
        const size_t firstDigit = hex ? 2 : 1;
        if (firstDigit >= body.size())
        {
            throw characterReferenceError(body, "is malformed");
        }

        const uint32_t base = hex ? 16u : 10u;
        uint32_t value = 0;
        for (size_t i = firstDigit; i < body.size(); ++i)
        {
            const int digit = digitValue(static_cast<unsigned char>(body[i]), hex);
            if (digit < 0)
            {
                throw characterReferenceError(body, "is malformed");
            }

            // Bailing out once past the Unicode range keeps value * base + digit
            // far below 2^32, so long digit strings can never wrap around.
            value = value * base + static_cast<uint32_t>(digit);
            if (value > MAX_CODE_POINT)
            {
                throw characterReferenceError(body, "is not a valid XML character");
            }
        }

        if (!isXmlChar(value))
        {
            throw characterReferenceError(body, "is not a valid XML character");
        }
        return value;
    }

    int XmlEntityCodec::digitValue(unsigned char c, bool hex)
    {
        if (c >= '0' && c <= '9')
        {
            return c - '0';
        }
        if (hex && c >= 'a' && c <= 'f')
        {
            return 10 + (c - 'a');
        }
        if (hex && c >= 'A' && c <= 'F')
        {
            return 10 + (c - 'A');
        }
        return -1;
    }

    bool XmlEntityCodec::isXmlChar(uint32_t codePoint)
    {
        // XML 1.0 production [2] Char.
        return codePoint == 0x9 || codePoint == 0xA || codePoint == 0xD ||
               (codePoint >= 0x20 && codePoint <= 0xD7FF) ||
               (codePoint >= 0xE000 && codePoint <= 0xFFFD) ||
               (codePoint >= 0x10000 && codePoint <= MAX_CODE_POINT);
    }

    void XmlEntityCodec::appendUtf8(uint32_t codePoint, std::string& out)
    {
        if (codePoint < 0x80)
        {
            out += static_cast<char>(codePoint);
        }
        else if (codePoint < 0x800)
        {
            out += static_cast<char>(0xC0 | (codePoint >> 6));
            out += static_cast<char>(0x80 | (codePoint & 0x3F));
        }
        else if (codePoint < 0x10000)
        {
            out += static_cast<char>(0xE0 | (codePoint >> 12));
            out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (codePoint & 0x3F));
        }
        else
        {
            out += static_cast<char>(0xF0 | (codePoint >> 18));
            out += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (codePoint & 0x3F));
        }
    }
}
