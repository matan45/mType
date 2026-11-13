#pragma once
#include <string>
#include <string_view>
#include <cstddef>
#include <vector>
#include <unordered_map>

namespace project
{
    struct XmlElement
    {
        std::string tagName;
        std::unordered_map<std::string, std::string> attributes;
        std::string content;
        std::vector<XmlElement> children;
    };

    class XmlParser
    {
    public:
        XmlParser() = default;

        XmlElement parse(const std::string& xml);

    private:
        void skipWhitespace(const std::string& xml, size_t& pos);

        void skipWhitespaceAndComments(const std::string& xml, size_t& pos);

        bool tryConsumeComment(const std::string& xml, size_t& pos);

        std::string parseTagName(const std::string& xml, size_t& pos);

        std::unordered_map<std::string, std::string> parseAttributes(const std::string& xml,
                                                                     size_t& pos,
                                                                     const std::string& tagName);

        // Reads a "..." or '...' value starting at pos and returns it entity-decoded.
        std::string parseAttributeValue(const std::string& xml,
                                        size_t& pos,
                                        const std::string& tagName,
                                        const std::string& attrName);

        std::vector<XmlElement> parseChildren(const std::string& xml, size_t& pos, const std::string& parentTag);

        // Parses one child element whose '<' was already consumed. Returns false
        // when the input ends before the start tag is closed (the child is dropped).
        bool parseChildElement(const std::string& xml, size_t& pos, XmlElement& child);

        // Index of the '>' closing the tag that starts at pos, skipping quoted
        // attribute values; npos when there is none.
        size_t findTagEnd(const std::string& xml, size_t pos);

        // Scans an element's content (pos = just after its start tag) to the
        // matching end tag; returns where the content ends.
        size_t findElementContentEnd(const std::string& xml, size_t& pos, const std::string& tagName);

        bool containsChildElement(const std::string& innerContent);

        // Comment-stripped, whitespace-trimmed, entity-decoded text of a leaf element.
        std::string extractLeafText(const std::string& xml,
                                    const std::string& innerContent,
                                    size_t contentStart,
                                    const std::string& tagName);

        static std::string decodeOrThrow(std::string_view raw,
                                         const std::string& where,
                                         const std::string& xml,
                                         size_t offset);

        static size_t lineAt(const std::string& xml, size_t offset);
    };
}
