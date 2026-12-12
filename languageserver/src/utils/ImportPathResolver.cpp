#include "ImportPathResolver.hpp"

#include "ProjectConfigProvider.hpp"

#include <filesystem>

namespace fs = std::filesystem;

namespace mtype::lsp::utils
{
    std::string normalizeImportPath(const std::string& path)
    {
        std::error_code ec;
        fs::path canonical = fs::weakly_canonical(fs::path(path), ec);
        return ec ? path : canonical.string();
    }

    std::string resolveImportFile(const ProjectConfigProvider* config,
                                  const std::string& fromFilePath,
                                  const std::string& importPath)
    {
        if (importPath.empty()) return "";
        const std::string baseDir = fs::path(fromFilePath).parent_path().string();
        std::string resolved;
        if (config && config->isLoaded()) {
            resolved = config->resolveImport(baseDir, importPath);
        }
        if (resolved.empty()) {
            resolved = (fs::path(baseDir) / importPath).string();
        }
        std::error_code ec;
        if (!fs::is_regular_file(fs::path(resolved), ec)) return "";
        return normalizeImportPath(resolved);
    }
}
