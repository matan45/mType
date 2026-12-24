#pragma once
#include <string>

namespace services
{
    // What a file to run or to load is. Its extension says so (in any case): a
    // source file is never looked into, so it cannot be taken for bytecode.
    enum class ScriptFileKind
    {
        Source,
        Bytecode, // .mtc
        Library   // .mtcLib
    };

    ScriptFileKind scriptFileKindOf(const std::string& path);

    // For what only a source file can be used for: compiling and importing.
    void requireSourceFile(const std::string& path);
}
