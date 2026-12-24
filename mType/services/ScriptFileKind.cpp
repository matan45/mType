#include "ScriptFileKind.hpp"
#include <algorithm>
#include <cctype>
#include <string_view>
#include "../errors/FileException.hpp"

namespace services
{
    namespace
    {
        // `ending` in lower case.
        bool endsWith(const std::string& path, std::string_view ending)
        {
            return path.size() >= ending.size() &&
                   std::equal(ending.rbegin(), ending.rend(), path.rbegin(), [](char expected, char actual) {
                       return expected == static_cast<char>(std::tolower(static_cast<unsigned char>(actual)));
                   });
        }
    }

    ScriptFileKind scriptFileKindOf(const std::string& path)
    {
        if (endsWith(path, ".mtc")) return ScriptFileKind::Bytecode;
        if (endsWith(path, ".mtclib")) return ScriptFileKind::Library;
        return ScriptFileKind::Source;
    }

    void requireSourceFile(const std::string& path)
    {
        if (scriptFileKindOf(path) == ScriptFileKind::Source) return;
        throw errors::FileException("'" + path + "' is compiled already, not a source file");
    }
}
