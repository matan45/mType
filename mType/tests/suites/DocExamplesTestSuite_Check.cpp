#include "DocExamplesTestSuite.hpp"
#include <cstddef>
#include <fstream>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

// MYT-555: the drift check behind DocExamplesTestSuite (see the header).
namespace tests::testSuite
{
    namespace
    {
        const std::string kFixtures = "mType/tests/testFiles/docExamples/";
        const std::string kFence = "```";

        struct Block
        {
            std::string fixture;  // the fence's fixture=... ("reflect/x.mt"); "" when absent
            size_t line = 0;      // 1-based line of the fence
            std::vector<std::string> text;
        };

        std::vector<std::string> readLines(const std::string& path)
        {
            std::ifstream in(path);
            if (!in)
            {
                throw std::runtime_error("cannot read " + path + " (run the tests from the repository root)");
            }
            std::vector<std::string> lines;
            for (std::string line; std::getline(in, line);)
            {
                lines.push_back(line);
            }
            return lines;
        }

        // Line endings and trailing blanks never count.
        std::string trimRight(std::string line)
        {
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
            {
                line.pop_back();
            }
            return line;
        }

        // A fixture imports "../../lib/..."; the docs show "lib/...".
        std::string asShown(const std::string& line)
        {
            static const std::regex relativeLib(R"__("(\.\./)+lib/)__");
            const std::string trimmed = trimRight(line);
            return trimmed.rfind("import ", 0) == 0 ? std::regex_replace(trimmed, relativeLib, "\"lib/") : trimmed;
        }

        std::vector<std::string> normalized(const std::vector<std::string>& lines)
        {
            std::vector<std::string> out;
            for (const auto& line : lines)
            {
                out.push_back(asShown(line));
            }
            while (!out.empty() && out.back().empty())
            {
                out.pop_back();
            }
            return out;
        }

        std::string fixtureOf(const std::string& fence)
        {
            static const std::regex named(R"__(fixture=(\S+\.mt))__");
            std::smatch match;
            return std::regex_search(fence, match, named) ? match[1].str() : std::string();
        }

        std::vector<Block> mtypeBlocks(const std::vector<std::string>& page)
        {
            std::vector<Block> blocks;
            for (size_t i = 0; i < page.size(); ++i)
            {
                if (trimRight(page[i]).rfind(kFence + "mtype", 0) != 0) continue;
                Block block{fixtureOf(page[i]), i + 1, {}};
                for (++i; i < page.size() && trimRight(page[i]) != kFence; ++i)
                {
                    block.text.push_back(page[i]);
                }
                blocks.push_back(std::move(block));
            }
            return blocks;
        }

        // "" when equal, else where the first difference is.
        std::string firstDifference(const std::string& where, const Block& block)
        {
            const std::vector<std::string> shown = normalized(block.text);
            const std::vector<std::string> fixture = normalized(readLines(kFixtures + block.fixture));
            for (size_t i = 0; i < shown.size() || i < fixture.size(); ++i)
            {
                const std::string a = i < shown.size() ? shown[i] : "<end of block>";
                const std::string b = i < fixture.size() ? fixture[i] : "<end of fixture>";
                if (a != b)
                {
                    return where + ":" + std::to_string(block.line + 1 + i) + " differs from " + block.fixture +
                           ":" + std::to_string(i + 1) + ": '" + a + "' vs '" + b + "'";
                }
            }
            return "";
        }
    }

    void checkDocPage(const DocPage& page)
    {
        const std::set<std::string> listed(page.fixtures.begin(), page.fixtures.end());
        std::set<std::string> shown;
        std::vector<std::string> drift;
        for (const Block& block : mtypeBlocks(readLines(page.markdown)))
        {
            const std::string where = page.markdown + ":" + std::to_string(block.line);
            if (block.fixture.empty())
            {
                if (page.everyBlock) drift.push_back(where + ": an mtype block without fixture=<file>.mt");
                continue;
            }
            else if (!listed.count(block.fixture))
            {
                drift.push_back(where + ": fixture " + block.fixture + " is not listed for this page");
            }
            else if (const std::string difference = firstDifference(page.markdown, block); !difference.empty())
            {
                drift.push_back(difference);
            }
            shown.insert(block.fixture);
        }
        for (const std::string& fixture : page.fixtures)
        {
            if (!shown.count(fixture)) drift.push_back(page.markdown + " does not show fixture " + fixture);
        }
        if (drift.empty()) return;
        std::string message = "the page's samples and their fixtures drifted apart:";
        for (const auto& item : drift)
        {
            message += "\n  - " + item;
        }
        throw std::runtime_error(message);
    }
}
