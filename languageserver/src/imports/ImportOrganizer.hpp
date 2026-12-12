#pragma once

#include "ImportStatements.hpp"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace mtype::lsp::imports
{
    // What the caller allows the organizer to take away; the organizer
    // itself never decides that a name is unused. Both default to "nothing".
    struct OrganizeOptions
    {
        // Remove this whole statement (never asked for `import lib`).
        std::function<bool(const ImportStatement&)> removeStatement;
        // Drop this name from a selective list. Asked once statements of the
        // same path are merged, and ignored when it would empty the list
        // (the list then stays whole), so a second run never prunes more.
        std::function<bool(const ImportName&)> dropName;
    };

    // The replacement of [start, end) in the content.
    struct OrganizeEdit
    {
        std::size_t start = 0;
        std::size_t end = 0;
        std::string replacement;
    };

    // MYT-442 — organizes the document's LEADING import block, shared by the
    // Organize Imports action and Format Document (which removes nothing).
    //
    //   - The block is the run of statements that starts the file's code;
    //     header comments before it stay as they are. Imports after other
    //     code are left alone.
    //   - A comment line between statements splits the block into groups,
    //     kept in order, each with its comment above it; blank lines inside
    //     the block go. Nothing is merged across groups.
    //   - In a group: `import lib` statements first, verbatim, in their
    //     order; selective imports of the same path merge into one, names
    //     de-duplicated and sorted, `as` aliases kept (except two different
    //     aliases of one name, which the parser can't hold in one statement:
    //     those stay apart); repeated wildcards collapse; the rest sorts by
    //     (`../` count, path, text). A statement with a comment inside or
    //     after it stays verbatim, unmerged. A group whose statements are all
    //     removed loses its comment too.
    //   - Canonical form: `import { A, B as C } from "p";`, `import * from "p";`.
    //   - Exactly one blank line between the block and the code after it.
    //     The document's newline style (`\r\n` or `\n`) is kept.
    //
    // nullopt when there is no leading block or nothing would change, so a
    // second run is always a no-op.
    std::optional<OrganizeEdit> organizeLeadingImports(const std::string& content,
                                                       const std::vector<token::Token>& tokens,
                                                       const OrganizeOptions& options = {});

    std::string applyOrganizeEdit(const std::string& content, const OrganizeEdit& edit);
}
