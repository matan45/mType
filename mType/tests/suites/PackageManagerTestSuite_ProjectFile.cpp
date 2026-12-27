#include "PackageManagerTestSuite.hpp"

#include <exception>
#include <stdexcept>
#include <string>
#include <vector>

#include "PackageEntries.hpp"
#include "SemVerRange.hpp"

// MYT-757: the <Package> entries of a project file: the ranges of versions that
// mType and mtpm take, and what mtpm add and remove write.
namespace tests::testSuite
{
    using packagemanager::PackageEntries;
    using packagemanager::SemVer;
    using packagemanager::SemVerRange;

    namespace
    {
        void requireVersions(const std::string& range, const std::vector<SemVer>& in, const std::vector<SemVer>& out)
        {
            const auto parsed = SemVerRange::parse(range);
            const auto requireAll = [&](const std::vector<SemVer>& versions, bool expected) {
                for (const auto& version : versions)
                {
                    if (parsed.satisfiedBy(version) == expected) continue;
                    throw std::runtime_error("'" + range + "' should " + (expected ? "" : "not ") + "have " + version.toString());
                }
            };
            requireAll(in, true);
            requireAll(out, false);
        }

        void checkRanges()
        {
            requireVersions("1.2.3", {{1, 2, 3}}, {{1, 2, 2}, {1, 2, 4}});
            requireVersions("=1.2.3", {{1, 2, 3}}, {{1, 2, 4}});
            requireVersions("1.2", {{1, 2, 0}, {1, 2, 9}}, {{1, 1, 9}, {1, 3, 0}});
            requireVersions("1", {{1, 0, 0}, {1, 9, 9}}, {{0, 9, 9}, {2, 0, 0}});
            for (const std::string range : {"1.x", "1.X", "1.*", "1.x.x", "^1", "~1", "^1.0", ">=1 <2", ">=1.0.0,<2.0.0", ">= 1.0.0 , < 2"})
            {
                requireVersions(range, {{1, 0, 0}, {1, 9, 9}}, {{0, 9, 9}, {2, 0, 0}});
            }
            requireVersions("^1.2.3", {{1, 2, 3}, {1, 3, 0}}, {{1, 2, 2}, {2, 0, 0}});
            requireVersions("^0.0.1", {{0, 0, 1}, {0, 9, 0}}, {{0, 0, 0}, {1, 0, 0}});
            requireVersions("~1.2.3", {{1, 2, 3}, {1, 2, 9}}, {{1, 2, 2}, {1, 3, 0}});
            requireVersions(">1.2.3", {{1, 2, 4}, {9, 0, 0}}, {{1, 2, 3}});
            requireVersions(">1.2", {{1, 3, 0}}, {{1, 2, 9}});
            requireVersions("<=1.2", {{0, 0, 0}, {1, 2, 9}}, {{1, 3, 0}});
            requireVersions("<1.2", {{1, 1, 9}}, {{1, 2, 0}});
            requireVersions("^0.9.0 || ^1.0.0", {{0, 9, 5}, {1, 5, 0}}, {{0, 8, 9}, {2, 0, 0}});
            for (const std::string range : {"*", "x", "latest", "^1 || *"})
            {
                requireVersions(range, {{0, 0, 0}, {999999999, 0, 0}}, {});
                if (!SemVerRange::parse(range).isAny()) throw std::runtime_error("'" + range + "' should be any version");
            }
            if (SemVerRange::parse(">=1").isAny()) throw std::runtime_error("'>=1' should not be any version");
        }

        // The whole text of one version. With a suffix it comes before the
        // version without, which every range but its own text prefers.
        void checkTexts()
        {
            const auto version = [](const std::string& text) { return SemVer::parse(text); };
            requireVersions("1.2.3-beta", {version("1.2.3-beta")}, {{1, 2, 3}, version("1.2.3-beta.1"), version("1.2.4-beta")});
            for (const std::string range : {"^1.2.0", "1.2.3", ">=1.0.0", "<2", "abc", "1.2.3.4", "1..2"})
            {
                requireVersions(range, {}, {version("1.2.3-beta")});
            }
            for (const std::string range : {"*", "latest"}) requireVersions(range, {version("1.2.3-beta")}, {});

            const std::vector<std::string> ascending = {"1.0.0-2", "1.0.0-10", "1.0.0-alpha", "1.0.0-alpha.9", "1.0.0-alpha.10",
                                                        "1.0.0-alpha.b", "1.0.0-beta", "1.0.0", "1.0.1-0", "1.0.1"};
            for (size_t i = 1; i < ascending.size(); ++i)
            {
                if (version(ascending[i - 1]) < version(ascending[i]) && version(ascending[i]) > version(ascending[i - 1])) continue;
                throw std::runtime_error(ascending[i - 1] + " should be before " + ascending[i]);
            }
            const auto any = SemVerRange::parse("*");
            const auto best = findBestMatch({{1, 0, 0}, version("2.0.0-rc.2"), {1, 1, 0}}, any).toString();
            const auto only = findBestMatch({version("2.0.0-rc.10"), version("2.0.0-rc.2")}, any).toString();
            if (best != "1.1.0" || only != "2.0.0-rc.10") throw std::runtime_error("'*' should not give " + best + ", " + only);
        }

        void checkRefusedVersions()
        {
            for (const std::string text : {"", "1.2", "1.2.3.4", "1.2.x", "v1.2.3", "-1.0.0", "1.2.3-", "1.2.3-a..b", "1.2.3-a b",
                                           "1.2.3+4", "1.2.3-../x", "1234567890.0.0", " 1.2.3"})
            {
                try
                {
                    SemVer::parse(text);
                }
                catch (const std::exception&)
                {
                    continue;
                }
                throw std::runtime_error("'" + text + "' should be no version");
            }
        }

        void checkRefusedRanges()
        {
            for (const std::string range : {"", " ", "^", "=>1.0.0", "^^1", "1.0.0 ||", "|| 1.0.0", "^latest", "=1..2",
                                            "~1.", "=1.2.3.4", "^1.x.3", "=1234567890", "=1.2.3-beta", ">=1.2.3-beta", " abc"})
            {
                try
                {
                    SemVerRange::parse(range);
                }
                catch (const std::exception& e)
                {
                    const std::string error = e.what();
                    if (error.find("Invalid version range '" + range + "'") == 0) continue;
                    throw std::runtime_error("the error should name '" + range + "': " + error);
                }
                throw std::runtime_error("'" + range + "' should be no range");
            }
        }

        const std::string kStart = "<Project Name=\"p\" Version=\"1.0.0\">\n";
        const std::string kEnd = "</Project>\n";
        const std::string kList = "  <Dependencies>\n    <Package Name=\"a\" Version=\"1.0.0\" />\n  </Dependencies>\n";

        void requireText(const std::string& what, const PackageEntries& entries, const std::string& expected)
        {
            if (entries.projectFile() == expected) return;
            throw std::runtime_error(what + ": expected\n" + expected + "got\n" + entries.projectFile());
        }

        void requireSet(const std::string& what, const packagemanager::PackageDependency& package,
                        const std::string& before, const std::string& after)
        {
            PackageEntries entries(kStart + before + kEnd);
            entries.set(package);
            requireText(what, entries, kStart + after + kEnd);
        }

        void checkAddedEntries()
        {
            requireSet("no section", {"a", "1.0.0"}, "", kList);
            requireSet("an empty section", {"a", "1.0.0"}, "  <Dependencies />\n", kList);
            requireSet("a section without packages", {"a", "1.0.0"}, "  <Dependencies>\n  </Dependencies>\n", kList);
            requireSet("a section on one line", {"a", "1.0.0"}, "  <Dependencies></Dependencies>\n", kList);
            requireSet("a comment", {"a", "1.0.0"}, "  <Dependencies>\n    <!-- </Dependencies> -->\n  </Dependencies>\n",
                       "  <Dependencies>\n    <!-- </Dependencies> -->\n    <Package Name=\"a\" Version=\"1.0.0\" />\n  </Dependencies>\n");
            requireSet("one more", {"b", ">=1.0.0 <2.0.0", "github:x/b"}, kList,
                       "  <Dependencies>\n    <Package Name=\"a\" Version=\"1.0.0\" />\n"
                       "    <Package Name=\"b\" Version=\"&gt;=1.0.0 &lt;2.0.0\" Source=\"github:x/b\" />\n  </Dependencies>\n");

            PackageEntries lines("\xEF\xBB\xBF<Project Name=\"p\">\r\n</Project>\r\n");
            lines.set({"a", "1.0.0"});
            requireText("the line ends of the file", lines,
                        "\xEF\xBB\xBF<Project Name=\"p\">\r\n  <Dependencies>\r\n"
                        "    <Package Name=\"a\" Version=\"1.0.0\" />\r\n  </Dependencies>\r\n</Project>\r\n");
        }

        void checkChangedEntries()
        {
            const std::string others = "    <!-- <Package Name=\"a\" Version=\"0.1.0\" /> -->\n    <Package Name=\"ab\" Version=\"1.0.0\"/>\n";
            const std::string changed = "    <Package Name=\"a\" Version=\"^2\" Source=\"github:x/a\" />\n";
            requireSet("a listed package, twice", {"a", "^2"},
                       "  <Dependencies>\n" + others + "    <Package Source='github:x/a' Version='&gt;=1' Name='a'></Package>\n"
                       "    <Package Name=\"a\" Version=\"3.0.0\" />\n  </Dependencies>\n",
                       "  <Dependencies>\n" + others + changed + "  </Dependencies>\n");
            requireSet("another source", {"a", "^2", "github:x/a"},
                       "  <Dependencies>\n    <Package Name=\"a\"\n             Version=\"1.0.0\" Source=\"github:y/a\" />\n  </Dependencies>\n",
                       "  <Dependencies>\n" + changed + "  </Dependencies>\n");
        }

        void checkRemovedEntries()
        {
            const std::string kept = "    <Package Name=\"b\" Version=\"1.0.0\" /> <!-- a -->\n";
            PackageEntries entries(kStart + "  <Dependencies>\n    <Package Name=\"a\" Version=\"1.0.0\" />\n" + kept +
                                   "    <Package Version=\"2.0.0\" Name=\"a\" ></Package>\n  </Dependencies>\n" + kEnd);
            if (entries.remove("c")) throw std::runtime_error("a package that is not listed was removed");
            if (!entries.remove("a")) throw std::runtime_error("the listed package was not found");
            requireText("both entries", entries, kStart + "  <Dependencies>\n" + kept + "  </Dependencies>\n" + kEnd);

            PackageEntries line(kStart + "  <Dependencies><Package Name=\"a\" Version=\"1\"/><Package Name=\"b\" Version=\"1\"/></Dependencies>\n" + kEnd);
            line.remove("a");
            requireText("one of a line", line,
                        kStart + "  <Dependencies><Package Name=\"b\" Version=\"1\"/></Dependencies>\n" + kEnd);
        }
    }

    void PackageManagerTestSuite::setupProjectFileTests()
    {
        const auto add = [this](const std::string& name, void (*check)()) {
            addCallbackTest("MYT-757 " + name, "", [check](services::ScriptAPI&) { check(); });
        };
        add("The forms of a version range", checkRanges);
        add("A text that is no version range", checkRefusedRanges);
        add("Versions with a suffix, and other texts", checkTexts);
        add("A text that is no version", checkRefusedVersions);
        add("A package is added to the project file", checkAddedEntries);
        add("A listed package is changed in the project file", checkChangedEntries);
        add("A package is removed from the project file", checkRemovedEntries);
    }
}
