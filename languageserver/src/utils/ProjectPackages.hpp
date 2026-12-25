#pragma once

#include <string>
#include <unordered_set>

namespace mtype::lsp {

/**
 * MYT-757 - the packages an `import lib` in a file may name: those of the
 * nearest .mtproj above the file, as for the compiler. Read when a file has
 * such an import; the one project of ProjectConfigProvider may be another.
 */
struct ProjectPackages {
    bool projectFound = false;
    std::string projectName;
    std::unordered_set<std::string> names;
    bool certain = true;  // false when the project file cannot be read in full

    static ProjectPackages above(const std::string& filePath);
};

} // namespace mtype::lsp
