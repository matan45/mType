#pragma once
#include "DependencyResolver.hpp"
#include "../../mType/project/XmlParser.hpp"
#include <cstddef>
#include <string>
#include <vector>

namespace packagemanager
{
    // The <Package> entries in the text of a .mtproj. An edit leaves the rest
    // of the file as it was written.
    class PackageEntries
    {
    public:
        explicit PackageEntries(const std::string& projectFile);

        // Adds the package, or changes the entry that lists it: its version,
        // and its source when `package` has one. Further entries of it go.
        void set(const PackageDependency& package);

        // False when the package is not listed.
        bool remove(const std::string& name);

        std::string projectFile() const { return byteOrderMark + text; }

    private:
        // From its '<' up to `end`, which is behind its last '>'.
        struct Entry
        {
            size_t start = 0;
            size_t end = 0;
            std::string source;
        };

        std::string byteOrderMark;
        std::string text;

        std::vector<Entry> entriesOf(const std::string& name) const;
        void add(const PackageDependency& package);
        void insertInto(const project::XmlElement& parent, const std::vector<std::string>& lines);
        void erase(const Entry& entry);

        size_t startOf(const project::XmlElement& element) const;
        size_t endOf(const project::XmlElement& element) const;
        size_t closingTagOf(const project::XmlElement& element) const;
        size_t endOfTag(size_t start) const;
        bool isEmptyTag(size_t end) const { return text[end - 2] == '/'; }
    };
}
