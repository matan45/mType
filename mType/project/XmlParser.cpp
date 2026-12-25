#include "XmlParser.hpp"
#include "XmlEntityCodec.hpp"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace project
{
    void XmlParser::skipWhitespace(const std::string& xml, size_t& pos)
    {
        while (pos < xml.size() && std::isspace(static_cast<unsigned char>(xml[pos])))
        {
            ++pos;
        }
    }

    bool XmlParser::tryConsumeComment(const std::string& xml, size_t& pos)
    {
        if (pos + 3 >= xml.size() || xml[pos] != '<' || xml[pos + 1] != '!' ||
            xml[pos + 2] != '-' || xml[pos + 3] != '-')
        {
            return false;
        }

        size_t end = xml.find("-->", pos + 4);
        if (end == std::string::npos)
        {
            pos = xml.size();
        }
        else
        {
            pos = end + 3;
        }
        return true;
    }

    void XmlParser::skipWhitespaceAndComments(const std::string& xml, size_t& pos)
    {
        for (;;)
        {
            skipWhitespace(xml, pos);
            if (!tryConsumeComment(xml, pos))
            {
                break;
            }
        }
    }

    std::string XmlParser::parseTagName(const std::string& xml, size_t& pos)
    {
        std::string name;
        while (pos < xml.size() && !std::isspace(static_cast<unsigned char>(xml[pos])) &&
               xml[pos] != '>' && xml[pos] != '/')
        {
            name += xml[pos++];
        }
        return name;
    }

    void XmlParser::parseTag(const std::string& xml, size_t& pos, XmlElement& element)
    {
        element.position = positionAt(xml, pos);
        element.tagName = parseTagName(xml, pos);
        const std::string& tagName = element.tagName;

        while (pos < xml.size())
        {
            skipWhitespace(xml, pos);

            if (pos >= xml.size() || xml[pos] == '>' || xml[pos] == '/')
            {
                break;
            }

            const size_t nameStart = pos;
            std::string attrName;
            while (pos < xml.size() && xml[pos] != '=' && xml[pos] != '>' && xml[pos] != '/' &&
                   !std::isspace(static_cast<unsigned char>(xml[pos])))
            {
                attrName += xml[pos++];
            }

            if (attrName.empty())
            {
                throw std::runtime_error("Invalid XML: expected attribute name in <" + tagName + "> (line " +
                                         std::to_string(lineAt(xml, nameStart)) + ")");
            }

            skipWhitespace(xml, pos);

            if (pos >= xml.size() || xml[pos] != '=')
            {
                throw std::runtime_error("Invalid XML: attribute '" + attrName + "' of <" + tagName +
                                         "> has no value (line " + std::to_string(lineAt(xml, nameStart)) + ")");
            }
            ++pos;

            skipWhitespace(xml, pos);

            element.valuePositions[attrName] = positionAt(xml, pos + 1);  // after the quote
            element.attributes[attrName] = parseAttributeValue(xml, pos, tagName, attrName);
        }
    }

    std::string XmlParser::parseAttributeValue(const std::string& xml,
                                               size_t& pos,
                                               const std::string& tagName,
                                               const std::string& attrName)
    {
        const std::string where = "attribute '" + attrName + "' of <" + tagName + ">";

        if (pos >= xml.size() || (xml[pos] != '"' && xml[pos] != '\''))
        {
            throw std::runtime_error("Invalid XML: value of " + where + " must be quoted (line " +
                                     std::to_string(lineAt(xml, pos)) + ")");
        }

        const char quote = xml[pos];
        const size_t valueStart = pos + 1;
        const size_t valueEnd = xml.find(quote, valueStart);
        if (valueEnd == std::string::npos)
        {
            throw std::runtime_error("Invalid XML: unterminated value of " + where + " (line " +
                                     std::to_string(lineAt(xml, pos)) + ")");
        }

        pos = valueEnd + 1;
        return decodeOrThrow(std::string_view(xml).substr(valueStart, valueEnd - valueStart), where, xml,
                             valueStart);
    }

    XmlElement XmlParser::parse(const std::string& xml)
    {
        size_t pos = 0;
        skipWhitespaceAndComments(xml, pos);

        if (xml.substr(pos, 5) == "<?xml")
        {
            pos = xml.find("?>", pos);
            if (pos != std::string::npos)
            {
                pos += 2;
            }
            skipWhitespaceAndComments(xml, pos);
        }

        if (pos >= xml.size() || xml[pos] != '<')
        {
            throw std::runtime_error("Invalid XML: expected '<'");
        }
        ++pos;

        XmlElement element;
        parseTag(xml, pos, element);

        skipWhitespaceAndComments(xml, pos);

        if (pos < xml.size() && xml[pos] == '/')
        {
            ++pos;
            if (pos < xml.size() && xml[pos] == '>')
            {
                ++pos;
            }
            return element;
        }

        if (pos < xml.size() && xml[pos] == '>')
        {
            ++pos;
        }

        element.children = parseChildren(xml, pos, element.tagName);

        return element;
    }

    std::vector<XmlElement> XmlParser::parseChildren(const std::string& xml,
                                                      size_t& pos,
                                                      const std::string& parentTag)
    {
        std::vector<XmlElement> children;

        while (pos < xml.size())
        {
            skipWhitespaceAndComments(xml, pos);
            if (pos >= xml.size())
            {
                break;
            }

            if (xml[pos] == '<')
            {
                if (pos + 1 < xml.size() && xml[pos + 1] == '/')
                {
                    pos += 2;
                    std::string closingTag = parseTagName(xml, pos);

                    while (pos < xml.size() && xml[pos] != '>')
                    {
                        ++pos;
                    }
                    if (pos < xml.size())
                    {
                        ++pos;
                    }

                    break;
                }

                ++pos;
                XmlElement child;
                if (parseChildElement(xml, pos, child))
                {
                    children.push_back(std::move(child));
                }
            }
            else
            {
                ++pos;
            }
        }

        return children;
    }

    bool XmlParser::parseChildElement(const std::string& xml, size_t& pos, XmlElement& child)
    {
        parseTag(xml, pos, child);

        skipWhitespaceAndComments(xml, pos);

        if (pos < xml.size() && xml[pos] == '/')
        {
            ++pos;
            if (pos < xml.size() && xml[pos] == '>')
            {
                ++pos;
            }
            return true;
        }

        if (pos >= xml.size() || xml[pos] != '>')
        {
            return false;
        }
        ++pos;

        const size_t contentStart = pos;
        const size_t contentEnd = findElementContentEnd(xml, pos, child.tagName);
        const std::string innerContent = xml.substr(contentStart, contentEnd - contentStart);

        if (containsChildElement(innerContent))
        {
            size_t parsePos = contentStart;
            child.children = parseChildren(xml, parsePos, child.tagName);
        }
        else
        {
            child.content = extractLeafText(xml, innerContent, contentStart, child.tagName);
        }

        while (pos < xml.size() && xml[pos] != '>')
        {
            ++pos;
        }
        if (pos < xml.size())
        {
            ++pos;
        }

        return true;
    }

    size_t XmlParser::findTagEnd(const std::string& xml, size_t pos)
    {
        char quote = '\0';
        for (; pos < xml.size(); ++pos)
        {
            const char c = xml[pos];
            if (quote != '\0')
            {
                if (c == quote)
                {
                    quote = '\0';
                }
            }
            else if (c == '"' || c == '\'')
            {
                quote = c;
            }
            else if (c == '>')
            {
                return pos;
            }
        }
        return std::string::npos;
    }

    size_t XmlParser::findElementContentEnd(const std::string& xml, size_t& pos, const std::string& tagName)
    {
        size_t depth = 1;
        size_t contentEnd = pos;

        while (pos < xml.size() && depth > 0)
        {
            if (xml[pos] == '<')
            {
                if (tryConsumeComment(xml, pos))
                {
                    continue;
                }
                if (pos + 1 < xml.size() && xml[pos + 1] == '/')
                {
                    --depth;
                    if (depth == 0)
                    {
                        contentEnd = pos;
                    }
                }
                else if (pos + 1 < xml.size() && xml[pos + 1] != '!')
                {
                    // Nested start tag: jump to its real end so a '>' or "/>"
                    // inside a quoted attribute value cannot skew the depth.
                    const size_t tagEnd = findTagEnd(xml, pos + 1);
                    if (tagEnd == std::string::npos)
                    {
                        throw std::runtime_error("Invalid XML: unterminated start tag or attribute value inside <" +
                                                 tagName + "> (line " + std::to_string(lineAt(xml, pos)) + ")");
                    }
                    if (tagEnd == pos + 1 || xml[tagEnd - 1] != '/')
                    {
                        ++depth;
                    }
                    pos = tagEnd;
                }
            }
            ++pos;
        }

        return contentEnd;
    }

    bool XmlParser::containsChildElement(const std::string& innerContent)
    {
        size_t innerPos = 0;
        while (innerPos < innerContent.size())
        {
            if (tryConsumeComment(innerContent, innerPos))
            {
                continue;
            }
            if (innerContent[innerPos] == '<' && innerPos + 1 < innerContent.size() &&
                innerContent[innerPos + 1] != '/')
            {
                return true;
            }
            ++innerPos;
        }
        return false;
    }

    std::string XmlParser::extractLeafText(const std::string& xml,
                                           const std::string& innerContent,
                                           size_t contentStart,
                                           const std::string& tagName)
    {
        std::string text;
        text.reserve(innerContent.size());
        size_t i = 0;
        while (i < innerContent.size())
        {
            if (tryConsumeComment(innerContent, i))
            {
                continue;
            }
            text += innerContent[i];
            ++i;
        }

        // Trim the raw text before decoding: surrounding whitespace is layout,
        // while a character reference such as "&#32;" is deliberate content.
        size_t start = 0;
        size_t end = text.size();
        while (start < end && std::isspace(static_cast<unsigned char>(text[start])))
        {
            ++start;
        }
        while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1])))
        {
            --end;
        }

        return decodeOrThrow(std::string_view(text).substr(start, end - start), "content of <" + tagName + ">",
                             xml, contentStart);
    }

    std::string XmlParser::decodeOrThrow(std::string_view raw,
                                         const std::string& where,
                                         const std::string& xml,
                                         size_t offset)
    {
        try
        {
            return XmlEntityCodec::decode(raw);
        }
        catch (const std::runtime_error& e)
        {
            throw std::runtime_error(std::string("Invalid XML: ") + e.what() + " in " + where + " (line " +
                                     std::to_string(lineAt(xml, offset)) + ")");
        }
    }

    size_t XmlParser::lineAt(const std::string& xml, size_t offset)
    {
        if (offset > xml.size())
        {
            offset = xml.size();
        }
        const auto newlines = std::count(xml.begin(), xml.begin() + static_cast<std::ptrdiff_t>(offset), '\n');
        return 1 + static_cast<size_t>(newlines);
    }

    XmlPosition XmlParser::positionAt(const std::string& xml, size_t offset)
    {
        offset = std::min(offset, xml.size());
        const size_t newline = offset == 0 ? std::string::npos : xml.rfind('\n', offset - 1);
        return {lineAt(xml, offset), newline == std::string::npos ? offset + 1 : offset - newline};
    }
}
