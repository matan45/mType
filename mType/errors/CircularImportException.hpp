#pragma once
#include "ScriptException.hpp"
#include "../util/CircularImport.hpp"

namespace errors
{
    // An import that leads back to a file still being imported, thrown at the
    // import that closes the circle.
    class CircularImportException : public ScriptException
    {
    public:
        CircularImportException(const std::string& importPath, const SourceLocation& loc)
            : ScriptException(util::circularImportMessage(importPath), loc)
        {
        }
    };
}
