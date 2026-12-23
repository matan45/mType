// MYT-469: XML entity decoding, single-quoted attribute values and the
// quote-aware tag scan in the .mtproj / .mtworkspace parser.
#include "WorkspaceTestSuite.hpp"
#include "../testFramework/TestTempDir.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../project/XmlEntityCodec.hpp"
#include "../../project/XmlParser.hpp"
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        using TextCases = std::vector<std::pair<std::string, std::string>>;

        void require(bool cond, const std::string& msg)
        {
            if (!cond) throw std::runtime_error(msg);
        }

        std::string hexBytes(const std::string& text)
        {
            static const char* digits = "0123456789ABCDEF";
            std::string out;
            for (unsigned char c : text)
            {
                if (!out.empty()) out += ' ';
                out += digits[c >> 4];
                out += digits[c & 0x0F];
            }
            return out;
        }

        void requireText(const std::string& expected, const std::string& actual, const std::string& context)
        {
            if (expected != actual)
            {
                throw std::runtime_error(context + ": expected '" + expected + "' [" + hexBytes(expected) +
                                         "], got '" + actual + "' [" + hexBytes(actual) + "]");
            }
        }

        // bool-threw idiom: the checks run outside the try block, so a missing
        // throw can never be swallowed by the catch. Returns the message.
        template <typename Fn>
        std::string expectThrows(Fn&& fn, const std::string& expectedSubstring, const std::string& context)
        {
            bool threw = false;
            std::string message;
            try
            {
                fn();
            }
            catch (const std::runtime_error& e)
            {
                threw = true;
                message = e.what();
            }
            require(threw, context + ": expected an error containing '" + expectedSubstring +
                               "', but nothing was thrown");
            require(message.find(expectedSubstring) != std::string::npos,
                    context + ": expected an error containing '" + expectedSubstring + "', got: " + message);
            return message;
        }

        void expectDecodeError(const std::string& input, const std::string& expectedSubstring)
        {
            expectThrows([&] { project::XmlEntityCodec::decode(input); }, expectedSubstring,
                         "decode(\"" + input + "\")");
        }

        void expectXmlParseError(const std::string& xml, const std::string& expectedSubstring)
        {
            const std::string message = expectThrows([&] { project::XmlParser().parse(xml); }, expectedSubstring,
                                                     "parse(\"" + xml + "\")");
            require(message.rfind("Invalid XML: ", 0) == 0,
                    "parse(\"" + xml + "\"): expected the error to start with 'Invalid XML: ', got: " + message);
        }

        void requireDecodes(const TextCases& cases)
        {
            for (const auto& [input, expected] : cases)
            {
                requireText(expected, project::XmlEntityCodec::decode(input), "decode(\"" + input + "\")");
            }
        }

        std::string attributeOf(const project::XmlElement& element, const std::string& name)
        {
            auto it = element.attributes.find(name);
            require(it != element.attributes.end(),
                    "Expected attribute '" + name + "' on <" + element.tagName + ">");
            return it->second;
        }

        void requireChildCount(const project::XmlElement& element, size_t expected)
        {
            require(element.children.size() == expected,
                    "Expected " + std::to_string(expected) + " children of <" + element.tagName + ">, got " +
                        std::to_string(element.children.size()));
        }
    }

    void WorkspaceTestSuite::setupXmlEntityTests()
    {
        // =============================================
        // XmlEntityCodec
        // =============================================

        addCallbackTest("XmlEntityCodec decodes predefined entities", "", [](services::ScriptAPI&) {
            requireDecodes({
                {"&amp;", "&"},
                {"&lt;", "<"},
                {"&gt;", ">"},
                {"&quot;", "\""},
                {"&apos;", "'"},
                {"a&amp;b&lt;c", "a&b<c"},
                {"no refs here", "no refs here"},
                {"", ""},
            });
        });

        addCallbackTest("XmlEntityCodec decodes numeric character references", "", [](services::ScriptAPI&) {
            requireDecodes({
                {"&#38;", "&"},
                {"&#x26;", "&"},
                {"&#x4a;", "J"},
                {"&#x4A;", "J"},
                {"&#0065;", "A"},
                {"&#x0000041;", "A"},
                {"&#9;", "\t"},
                {"&#xA;", "\n"},
                {"&#xD;", "\r"},
                {"&#x20;", " "},
                {"a&#38;b&#65;", "a&bA"},
            });
        });

        addCallbackTest("XmlEntityCodec encodes character references as UTF-8", "", [](services::ScriptAPI&) {
            // Expected bytes are spelled as \x escapes: the build has no /utf-8
            // flag, and a \x escape is split from any following hex-like text.
            requireDecodes({
                {"&#x7F;", "\x7F"},
                {"&#x80;", "\xC2\x80"},
                {"&#xE9;", "\xC3\xA9"},
                {"&#233;", "\xC3\xA9"},
                {"&#x7FF;", "\xDF\xBF"},
                {"&#x800;", "\xE0\xA0\x80"},
                {"&#xD7FF;", "\xED\x9F\xBF"},
                {"&#xE000;", "\xEE\x80\x80"},
                {"&#x20AC;", "\xE2\x82\xAC"},
                {"&#xFFFD;", "\xEF\xBF\xBD"},
                {"&#x10000;", "\xF0\x90\x80\x80"},
                {"&#x1F600;", "\xF0\x9F\x98\x80"},
                {"&#x10FFFF;", "\xF4\x8F\xBF\xBF"},
                {"caf&#xE9;!", "caf" "\xC3\xA9" "!"},
            });
        });

        addCallbackTest("XmlEntityCodec rejects unknown and unterminated references", "", [](services::ScriptAPI&) {
            for (const char* input : {"&foo;", "&nbsp;", "&AMP;", "AT&T;"})
            {
                expectDecodeError(input, "unknown entity");
            }
            expectDecodeError("&;", "empty entity reference");
            for (const char* input : {"a & b", "a&", "&", "&&amp;"})
            {
                expectDecodeError(input, "bare '&'");
            }
            for (const char* input : {"&amp b", "&#38", "&lt<", "R&D"})
            {
                expectDecodeError(input, "is missing ';'");
            }
        });

        addCallbackTest("XmlEntityCodec rejects malformed character references", "", [](services::ScriptAPI&) {
            for (const char* input : {"&#;", "&#x;", "&#xZZ;", "&#12a;", "&#-1;", "&#X26;"})
            {
                expectDecodeError(input, "is malformed");
            }
        });

        addCallbackTest("XmlEntityCodec rejects non-XML characters and overflow", "", [](services::ScriptAPI&) {
            // The overflow rows would wrap to 'A' (0x41) in a 32-bit accumulator.
            for (const char* input : {"&#0;", "&#x0;", "&#x1;", "&#8;", "&#xB;", "&#xD800;", "&#xDFFF;",
                                      "&#55296;", "&#xFFFE;", "&#xFFFF;", "&#x110000;", "&#1114112;",
                                      "&#x100000041;", "&#4294967361;", "&#99999999999999999999;"})
            {
                expectDecodeError(input, "is not a valid XML character");
            }
        });

        addCallbackTest("XmlEntityCodec decodes exactly once", "", [](services::ScriptAPI&) {
            requireDecodes({
                {"&amp;lt;", "&lt;"},
                {"&amp;amp;", "&amp;"},
                {"&amp;#38;", "&#38;"},
                {"&#38;amp;", "&amp;"},
                {"&#x26;#x26;", "&#x26;"},
            });
        });

        addCallbackTest("XmlEntityCodec escape round-trips through decode", "", [](services::ScriptAPI&) {
            requireText("Tom &amp; Jerry&apos;s &lt;&quot;Game&quot;&gt;",
                        project::XmlEntityCodec::escape("Tom & Jerry's <\"Game\">"), "escape");
            requireText("src/**/*.mt", project::XmlEntityCodec::escape("src/**/*.mt"), "escape(glob)");

            for (const std::string original : {std::string("Tom & Jerry's <\"Game\">"), std::string("src/**/*.mt"),
                                               std::string("caf" "\xC3\xA9"), std::string("&amp;"), std::string()})
            {
                requireText(original, project::XmlEntityCodec::decode(project::XmlEntityCodec::escape(original)),
                            "decode(escape(\"" + original + "\"))");
            }
        });

        // =============================================
        // XmlParser: decoding
        // =============================================

        addCallbackTest("XmlParser decodes entities in attribute values", "", [](services::ScriptAPI&) {
            auto root = project::XmlParser().parse(
                "<Project Name=\"Tom &amp; Jerry's Game\" Version=\"&gt;=1.0.0\"><Item Name=\"a&#38;b\"/></Project>");

            requireText("Tom & Jerry's Game", attributeOf(root, "Name"), "root Name");
            requireText(">=1.0.0", attributeOf(root, "Version"), "root Version");
            requireChildCount(root, 1);
            requireText("a&b", attributeOf(root.children[0], "Name"), "child Name");
        });

        addCallbackTest("XmlParser decodes entities in leaf content", "", [](services::ScriptAPI&) {
            auto root = project::XmlParser().parse(
                "<Root><Include>a &lt;b&gt; &amp;&amp; c &quot;q&quot; &apos;s&apos; &#x26;</Include></Root>");

            requireChildCount(root, 1);
            requireText("a <b> && c \"q\" 's' &", root.children[0].content, "Include content");
        });

        addCallbackTest("XmlParser escaped markup in content creates no children", "", [](services::ScriptAPI&) {
            auto root = project::XmlParser().parse("<Root><Item>&lt;Child/&gt;</Item></Root>");

            requireChildCount(root, 1);
            requireChildCount(root.children[0], 0);
            requireText("<Child/>", root.children[0].content, "Item content");
        });

        addCallbackTest("XmlParser trims raw whitespace before decoding content", "", [](services::ScriptAPI&) {
            auto root = project::XmlParser().parse("<Root><A>&#x20;x&#x20;</A><B>  &#32;y  </B></Root>");

            requireChildCount(root, 2);
            requireText(" x ", root.children[0].content, "A content");
            requireText(" y", root.children[1].content, "B content");
        });

        addCallbackTest("XmlParser ignores entities inside comments", "", [](services::ScriptAPI&) {
            auto root = project::XmlParser().parse(
                "<Root><!-- &bogus; & --><Item><!-- &#xZZ; -->v&amp;w</Item></Root>");

            requireChildCount(root, 1);
            requireText("v&w", root.children[0].content, "Item content");
        });

        // =============================================
        // XmlParser: quoting and tag structure
        // =============================================

        addCallbackTest("XmlParser accepts single-quoted attribute values", "", [](services::ScriptAPI&) {
            // Before MYT-469 this put Directory on <Package> and dropped <Output>.
            auto root = project::XmlParser().parse(
                "<Root A='1' B=\"2\"><Package Name='a' Version='1.0'/><Output Directory=\"build\"/></Root>");

            requireText("1", attributeOf(root, "A"), "root A");
            requireText("2", attributeOf(root, "B"), "root B");
            requireChildCount(root, 2);
            requireText("Package", root.children[0].tagName, "first child");
            requireText("a", attributeOf(root.children[0], "Name"), "Package Name");
            requireText("1.0", attributeOf(root.children[0], "Version"), "Package Version");
            require(root.children[0].attributes.size() == 2, "Expected exactly 2 attributes on <Package>");
            requireText("Output", root.children[1].tagName, "second child");
            requireText("build", attributeOf(root.children[1], "Directory"), "Output Directory");
        });

        addCallbackTest("XmlParser handles quotes nested in attribute values", "", [](services::ScriptAPI&) {
            auto root = project::XmlParser().parse("<Root A='say \"hi\"' B=\"it's\" C='&apos;&quot;'/>");

            requireText("say \"hi\"", attributeOf(root, "A"), "A");
            requireText("it's", attributeOf(root, "B"), "B");
            requireText("'\"", attributeOf(root, "C"), "C");
        });

        addCallbackTest("XmlParser keeps siblings after '>' in a nested attribute value", "", [](services::ScriptAPI&) {
            for (const char* xml : {"<Root><A><Item Name=\"a > b\"/></A><B/></Root>",
                                    "<Root><A><Item Name='a > b'/></A><B/></Root>"})
            {
                auto root = project::XmlParser().parse(xml);

                requireChildCount(root, 2);
                requireText("A", root.children[0].tagName, std::string(xml) + " first child");
                requireText("B", root.children[1].tagName, std::string(xml) + " second child");
                requireChildCount(root.children[0], 1);
                requireText("a > b", attributeOf(root.children[0].children[0], "Name"), std::string(xml) + " Name");
            }
        });

        addCallbackTest("XmlParser keeps siblings after '/>' in a nested attribute value", "", [](services::ScriptAPI&) {
            auto root = project::XmlParser().parse("<Root><A><Item Name=\"x/>y\"><Leaf/></Item></A><B/></Root>");

            requireChildCount(root, 2);
            requireText("B", root.children[1].tagName, "second child");
            const auto& a = root.children[0];
            requireChildCount(a, 1);
            requireText("x/>y", attributeOf(a.children[0], "Name"), "Item Name");
            requireChildCount(a.children[0], 1);
            requireText("Leaf", a.children[0].children[0].tagName, "Item child");
        });

        addCallbackTest("XmlParser rejects malformed attributes", "", [](services::ScriptAPI&) {
            expectXmlParseError("<Root Name=x/>", "value of attribute 'Name' of <Root> must be quoted");
            expectXmlParseError("<Root Name=\"x/>", "unterminated value of attribute 'Name' of <Root>");
            expectXmlParseError("<Root Name='x/>", "unterminated value of attribute 'Name' of <Root>");
            expectXmlParseError("<Root Name/>", "attribute 'Name' of <Root> has no value");
            expectXmlParseError("<Root><Item Disabled /></Root>", "attribute 'Disabled' of <Item> has no value");
            expectXmlParseError("<Root =\"x\"/>", "expected attribute name in <Root>");
            expectXmlParseError("<Root><A><B Name=\"x/></A></Root>",
                                "unterminated start tag or attribute value inside <A>");
        });

        // =============================================
        // XmlParser: error context
        // =============================================

        addCallbackTest("XmlParser decode errors name the attribute and line", "", [](services::ScriptAPI&) {
            expectXmlParseError("<Root>\n  <Item\n    Name=\"a & b\"/>\n</Root>",
                                "bare '&' (write it as '&amp;') in attribute 'Name' of <Item> (line 3)");
            expectXmlParseError("<Root>\r\n<Item Name=\"&x;\"/>\r\n</Root>",
                                "unknown entity '&x;' in attribute 'Name' of <Item> (line 2)");
        });

        addCallbackTest("XmlParser decode errors name the content element and line", "", [](services::ScriptAPI&) {
            expectXmlParseError("<Root>\n<Include>src/&bogus;</Include>\n</Root>",
                                "Invalid XML: unknown entity '&bogus;' in content of <Include> (line 2)");
            expectXmlParseError("<Project><Source><Include>a&b</Include></Source></Project>",
                                "entity reference '&b' is missing ';' in content of <Include>");
        });

        // =============================================
        // ProjectConfigParser end to end
        // =============================================

        addCallbackTest("ProjectConfigParser decodes entities in .mtproj (MYT-469)", "", [](services::ScriptAPI&) {
            project::ProjectConfigParser parser;
            auto config = parser.parse("mType/tests/testFiles/projectManifest/TestProjectWithEntities.mtproj");

            requireText("Tom & Jerry's Game", config->name, "name");
            requireText("1.0.0", config->version, "version");
            require(config->source.include.size() == 1, "Expected 1 include pattern");
            requireText("src/**/*.mt", config->source.include[0], "include pattern");
            requireText("build", config->output.directory, "output directory");

            const auto& packages = config->dependencies.packages;
            require(packages.size() == 2, "Expected 2 packages, got " + std::to_string(packages.size()));
            requireText("mathlib", packages[0].name, "package 0 name");
            requireText(">=1.0.0 <2.0.0", packages[0].versionRange, "package 0 version range");
            requireText("https://example.com/mathlib.git?ref=v1&depth=1", packages[0].source, "package 0 source");
            requireText("rangelib", packages[1].name, "package 1 name");
            requireText(">=2.0.0", packages[1].versionRange, "package 1 version range");

            // <Imports> follows the raw '>' in <Dependencies>; the old parser lost it.
            require(config->imports.searchPaths.size() == 1, "Expected 1 search path");
            requireText("lib", config->imports.searchPaths[0], "search path");
            auto alias = config->imports.aliases.find("@core");
            require(alias != config->imports.aliases.end(), "Expected single-quoted alias '@core'");
            requireText("src/core", alias->second, "@core path");

            require(!config->resolvedSourceFiles.empty(), "Expected resolved source files for the decoded glob");
        });

        addCallbackTest("ProjectConfigParser rejects .mtproj with a bare '&'", "", [](services::ScriptAPI&) {
            const auto tempPath = tests::testFramework::TestTempDir::path() / "_myt469_bare_amp.mtproj";
            {
                std::ofstream out(tempPath);
                out << "<Project Name=\"R&D\" Version=\"1.0.0\"><Source><Include>*.mt</Include></Source></Project>";
            }

            std::string message;
            try
            {
                message = expectThrows([&] { project::ProjectConfigParser().parse(tempPath.string()); },
                                       "in attribute 'Name' of <Project>", "ProjectConfigParser::parse");
            }
            catch (...)
            {
                std::error_code ec;
                std::filesystem::remove(tempPath, ec);
                throw;
            }
            std::error_code ec;
            std::filesystem::remove(tempPath, ec);

            require(message.rfind("Invalid XML: ", 0) == 0, "Expected an 'Invalid XML: ' error, got: " + message);
        });
    }
}
