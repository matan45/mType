#include "ImportPathResolver.hpp"

#include "PathText.hpp"
#include "ProjectConfigProvider.hpp"

#include <filesystem>

namespace fs = std::filesystem;

namespace mtype::lsp::utils
{
    std::string normalizeImportPath(const std::string& path)
    {
        std::error_code ec;
        fs::path canonical = fs::weakly_canonical(PathText::toPath(path), ec);
        return ec ? path : PathText::toUtf8(canonical);
    }

    std::string resolveImportFile(const ProjectConfigProvider* config,
                                  const std::string& fromFilePath,
                                  const std::string& importPath)
    {
        if (importPath.empty()) return "";
        const std::string baseDir = PathText::toUtf8(PathText::toPath(fromFilePath).parent_path());
        std::string resolved;
        if (config && config->isLoaded()) {
            resolved = config->resolveImport(baseDir, importPath);
        }
        if (resolved.empty()) {
            resolved = PathText::toUtf8(PathText::toPath(baseDir) / PathText::toPath(importPath));
        }
        std::error_code ec;
        if (!fs::is_regular_file(PathText::toPath(resolved), ec)) return "";
        return normalizeImportPath(resolved);
    }
}
