#pragma once

#include "ImportStatements.hpp"
#include "../utils/LSPTypes.hpp"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace mtype::lsp
{
    struct Document;
    class ProjectConfigProvider;
    class ProjectImports;
}

namespace mtype::lsp::imports
{
    // The `@alias/...` spelling of `symbolFilePath` when a project alias
    // directory contains it, through the LONGEST such directory (ties: the
    // alias name), with the `.mt` the parser requires. "" otherwise.
    std::string aliasImportSpelling(const ProjectImports& rules, const std::string& symbolFilePath);

    // A project alias and its directory, canonicalized once.
    struct AliasDirectory
    {
        std::string alias;
        std::string directory;  // weakly_canonical, native form
    };

    // MYT-441 — the one place that writes an import for a quick fix, the
    // implement-interface refactor, or auto-import completion.
    //
    // Existing statements are matched by the FILE their path resolves to (as
    // ImportResolver resolves it), not by spelling:
    //   - a wildcard import of that file already makes every name visible:
    //     no edit;
    //   - names a selective import of that file already lists: no edit;
    //   - otherwise the missing names are added to that selective import's
    //     list (`{ A }` -> `{ A, B }`, keeping `as` aliases and a trailing
    //     comma);
    //   - with no import of the file, one new `import { A, B } from "...";`
    //     line goes after the last import statement in the first 50 lines
    //     (after its `;`, so never inside a multi-line import), spelled
    //     through a project alias when one covers the file, else relative.
    // Applying the edits and asking again yields no edit.
    //
    // Auto-import completion asks once per candidate on every keystroke, so
    // the filesystem work (resolving the document's imports, canonicalizing
    // alias directories) is done once per builder, on first use.
    class ImportEditBuilder
    {
    public:
        // `config` may be null: no project then.
        ImportEditBuilder(const Document& doc, const std::shared_ptr<ProjectConfigProvider>& config);

        // How an import of `symbolPath` (a file path) is spelled from this document.
        std::string spellingFor(const std::string& symbolPath) const;

        // The edits that make `names`, declared in `symbolPath`, visible.
        std::vector<TextEdit> edits(const std::vector<std::string>& names, const std::string& symbolPath) const;

    private:
        const std::vector<std::string>& resolvedFiles() const;
        const std::vector<AliasDirectory>& aliasDirectories() const;
        int newImportLine() const;

        const Document& doc_;
        std::string docPath_;
        std::shared_ptr<const ProjectImports> rules_;  // of the document's project
        std::vector<ImportStatement> statements_;
        mutable std::optional<std::vector<std::string>> resolvedFiles_;  // per statement; "" for `lib`
        mutable std::optional<std::vector<AliasDirectory>> aliasDirectories_;
    };
}
