#pragma once

#include <string>

namespace util
{
    /// The error for an import that leads back to a file still being imported.
    /// Shared by the import resolvers and the language server. `importPath` is
    /// the path as the import that closes the circle writes it.
    inline std::string circularImportMessage(const std::string& importPath)
    {
        return "Circular import detected: " + importPath;
    }
}
