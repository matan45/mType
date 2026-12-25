#pragma once
#include <string>

// MYT-757: what the compiler and the language server say of an `import lib`
// that names no package.
namespace util
{
    inline const std::string NO_PROJECT_HAS_PACKAGE = "no project above the script lists it as a <Package>";

    inline std::string notAPackageOf(const std::string& project)
    {
        return "it is not a <Package> of project '" + project + "'";
    }

    inline std::string libraryImportMessage(const std::string& library, const std::string& reason)
    {
        return "Cannot import library '" + library + "': " + reason;
    }
}
