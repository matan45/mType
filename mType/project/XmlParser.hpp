#pragma once
#include <string>
#include <string_view>
#include <cstddef>
#include <vector>
#include <unordered_map>

namespace project
{
    // From 1, as an editor counts them.
    struct XmlPosition
    {
        size_t line = 0;
        size_t column = 0;
    };

    struct XmlElement
    {
        std::string tagName;
        XmlPosition position;  // of its name
        std::unordered_map<std::string, std::string> attributes;
        std::unordered_map<std::string, XmlPosition> valuePositions;  // of an attribute's value, by its name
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

        // Reads the tag's name and attributes into `element`.
        void parseTag(const std::string& xml, size_t& pos, XmlElement& element);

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
        static XmlPosition positionAt(const std::string& xml, size_t offset);
    };
}
