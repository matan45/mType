#pragma once

#include <string>

namespace mtype::lsp
{
    class ProjectImports;

    namespace utils
    {
        // The canonical path (weakly_canonical) of `path`, or `path` itself
        // when it can't be canonicalized. How ImportResolver keys files.
        std::string normalizeImportPath(const std::string& path);

        // MYT-441 — the file an `import ... from "<importPath>"` written in
        // `fromFilePath` names, resolved as ImportResolver does: through the
        // rules of the file's project first (mt_modules and `.mtproj` aliases,
        // search paths), then relative to the importing file. Normalized; ""
        // when it names no existing file.
        std::string resolveImportFile(const ProjectImports& rules,
                                      const std::string& fromFilePath,
                                      const std::string& importPath);
    }
}
