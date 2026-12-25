#include "FileText.hpp"
#include "PathText.hpp"

#include <fstream>
#include <ios>

namespace mtype::lsp::utils
{
    bool readFileText(const std::string& path, std::string& text)
    {
        std::ifstream stream(PathText::toPath(path), std::ios::binary | std::ios::ate);
        if (!stream) return false;
        const std::streamoff size = stream.tellg();
        if (size < 0) return false;
        text.resize(static_cast<std::size_t>(size));
        stream.seekg(0);
        stream.read(text.data(), size);
        text.resize(static_cast<std::size_t>(stream.gcount()));
        if (text.rfind("\xEF\xBB\xBF", 0) == 0) text.erase(0, 3);
        return true;
    }
}
