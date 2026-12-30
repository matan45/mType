#include "ImportProximity.hpp"

#include "../utils/PathText.hpp"
#include "../utils/UriUtils.hpp"

#include <cctype>
#include <filesystem>

namespace fs = std::filesystem;

namespace mtype::lsp::analysis
{
    namespace
    {
        // Lexically normal, with a Windows drive letter upper-cased: clients
        // spell `c:` and `C:` for the same file (UriUtils::canonicalFileUri
        // keeps the case it is given).
        fs::path comparablePath(const std::string& path)
        {
            std::string s = PathText::toGenericUtf8(PathText::toPath(path).lexically_normal());
            if (s.size() >= 2 && s[1] == ':') s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])));
            return PathText::toPath(s);
        }
    }

    ImportProximity importProximity(const std::string& candidateFileUri, const std::string& referencingFilePath)
    {
        ImportProximity out;
        if (referencingFilePath.empty()) return out;
        // Lexical only (no filesystem access): completion ranks every prefix
        // match on each keystroke, and index URIs are already canonical.
        const fs::path candidate = comparablePath(UriUtils::uriToFilePath(candidateFileUri));
        const fs::path fromDir = comparablePath(referencingFilePath).parent_path();
        const fs::path rel = candidate.lexically_relative(fromDir);
        if (rel.empty()) return out;  // different roots (another drive)
        out.upSteps = 0;
        out.segments = 0;
        bool leading = true;
        for (const auto& part : rel) {
            ++out.segments;
            if (leading && part == "..") ++out.upSteps;
            else leading = false;
        }
        return out;
    }
}
