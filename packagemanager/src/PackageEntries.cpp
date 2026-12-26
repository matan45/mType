#include "PackageEntries.hpp"
#include "../../mType/project/XmlEntityCodec.hpp"
#include <algorithm>

namespace packagemanager
{
    using project::XmlElement;

    namespace
    {
        const std::string BYTE_ORDER_MARK = "\xEF\xBB\xBF";

        std::string tagOf(const PackageDependency& package)
        {
            const auto attribute = [](const std::string& name, const std::string& value) {
                return " " + name + "=\"" + project::XmlEntityCodec::escape(value) + "\"";
            };
            return "<Package" + attribute("Name", package.name) + attribute("Version", package.versionRange) +
                   (package.source.empty() ? "" : attribute("Source", package.source)) + " />";
        }
    }

    PackageEntries::PackageEntries(const std::string& projectFile)
        : byteOrderMark(projectFile.rfind(BYTE_ORDER_MARK, 0) == 0 ? BYTE_ORDER_MARK : ""),
          text(projectFile.substr(byteOrderMark.size()))
    {
    }

    void PackageEntries::set(const PackageDependency& package)
    {
        const auto listed = entriesOf(package.name);
        if (listed.empty()) return add(package);

        // From the last one on: the places of those before it stay right.
        for (size_t i = listed.size() - 1; i > 0; --i) erase(listed[i]);
        PackageDependency changed = package;
        if (changed.source.empty()) changed.source = listed[0].source;
        text.replace(listed[0].start, listed[0].end - listed[0].start, tagOf(changed));
    }

    bool PackageEntries::remove(const std::string& name)
    {
        const auto listed = entriesOf(name);
        std::for_each(listed.rbegin(), listed.rend(), [this](const Entry& entry) { erase(entry); });
        return !listed.empty();
    }

    std::vector<PackageEntries::Entry> PackageEntries::entriesOf(const std::string& name) const
    {
        std::vector<Entry> entries;
        const auto valueOf = [](const XmlElement& element, const std::string& attribute) {
            const auto found = element.attributes.find(attribute);
            return found == element.attributes.end() ? "" : found->second;
        };
        for (const auto& section : project::XmlParser().parse(text).children)
        {
            if (section.tagName != "Dependencies") continue;
            for (const auto& package : section.children)
            {
                if (package.tagName != "Package" || valueOf(package, "Name") != name) continue;
                entries.push_back({startOf(package), endOf(package), valueOf(package, "Source")});
            }
        }
        return entries;
    }

    void PackageEntries::add(const PackageDependency& package)
    {
        const XmlElement project = project::XmlParser().parse(text);
        for (const auto& section : project.children)
        {
            if (section.tagName == "Dependencies") return insertInto(section, {tagOf(package)});
        }
        insertInto(project, {"<Dependencies>", "  " + tagOf(package), "</Dependencies>"});
    }

    void PackageEntries::insertInto(const XmlElement& parent, const std::vector<std::string>& lines)
    {
        const std::string newline = text.find("\r\n") == std::string::npos ? "\n" : "\r\n";
        const size_t start = startOf(parent);
        const size_t line = start == 0 ? 0 : text.rfind('\n', start - 1) + 1;
        const std::string indent = text.substr(line, text.find_first_not_of(" \t", line) - line);
        std::string block;
        for (const auto& added : lines) block += indent + "  " + added + newline;

        if (const size_t end = endOfTag(start); isEmptyTag(end))
        {
            const size_t name = text.find_last_not_of(" \t\r\n", end - 3) + 1;
            text.replace(name, end - name, ">" + newline + block + indent + "</" + parent.tagName + ">");
            return;
        }
        const size_t closing = closingTagOf(parent);
        const size_t before = text.find_last_not_of(" \t", closing - 1) + 1;
        if (text[before - 1] == '\n') text.insert(before, block);
        else text.insert(closing, newline + block + indent);
    }

    void PackageEntries::erase(const Entry& entry)
    {
        const size_t start = text.find_last_not_of(" \t", entry.start - 1) + 1;
        const size_t end = text.find_first_not_of(" \t\r", entry.end);
        const bool isLine = text[start - 1] == '\n' && end != std::string::npos && text[end] == '\n';
        if (isLine) text.erase(start, end + 1 - start);
        else text.erase(entry.start, entry.end - entry.start);
    }

    size_t PackageEntries::startOf(const XmlElement& element) const
    {
        size_t line = 0;
        for (size_t i = 1; i < element.position.line; ++i) line = text.find('\n', line) + 1;
        return line + element.position.column - 2;  // counted from 1, and of the name
    }

    size_t PackageEntries::endOf(const XmlElement& element) const
    {
        const size_t end = endOfTag(startOf(element));
        return isEmptyTag(end) ? end : endOfTag(closingTagOf(element));
    }

    size_t PackageEntries::closingTagOf(const XmlElement& element) const
    {
        const std::string tag = "</" + element.tagName;
        const std::string comment = "<!--";
        size_t from = element.children.empty() ? endOfTag(startOf(element)) : endOf(element.children.back());
        while (true)
        {
            const size_t found = text.find(tag, from);
            const size_t hidden = text.find(comment, from);
            if (found < hidden || hidden == std::string::npos) return found;
            from = text.find("-->", hidden);
        }
    }

    size_t PackageEntries::endOfTag(size_t start) const
    {
        char quote = '\0';  // a value may have a '>'
        for (size_t at = start; at < text.size(); ++at)
        {
            const char c = text[at];
            if (quote != '\0') quote = c == quote ? '\0' : quote;
            else if (c == '"' || c == '\'') quote = c;
            else if (c == '>') return at + 1;
        }
        return text.size();
    }
}
