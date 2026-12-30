#pragma once

#include "StandardLibraryLocations.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace util
{
    // A folder with the reflection library in it, in either layout:
    // reflect/Class.mt or (mTypeLib) core/reflect/Class.mt.
    struct StandardLibraryRoot
    {
        std::string directory;
        std::string classFile;  // canonical path of its Class.mt
    };

    /**
     * @brief MYT-718: where to look for the standard library of a program
     *
     * Only file names are checked here. The caller parses a candidate's
     * Class.mt and takes the first one that is lib/reflect's. The compiler and
     * the language server share this search, so they agree on the library.
     */
    struct StandardLibrarySearch
    {
        std::vector<std::string> usedFiles;     // files the program imports
        std::vector<std::string> searchPaths;   // the project's, in order
        std::vector<std::string> aliasTargets;  // the project's, by alias name
        std::string projectRoot;                // set when imports must stay inside it
        StandardLibraryLocations locations;

        /// In order: the library the program already imports files from (a
        /// second copy would declare its classes twice), the search paths, the
        /// aliases, MTYPE_LIB, the lib folder beside the executable.
        std::vector<StandardLibraryRoot> roots() const;

        /// The Class.mt of a library folder above `fromFile`. It is only
        /// named in the error: nothing told us to use it.
        static std::optional<std::string> classFileNear(const std::string& fromFile);

        /// Whether `file` is one an import of this program may name.
        bool mayImport(const std::string& file) const;
    };

    std::optional<StandardLibraryRoot> standardLibraryIn(const std::filesystem::path& directory);

    /// Whether `file` lies in a standard library folder.
    bool isStandardLibraryFile(const std::string& file);
}
