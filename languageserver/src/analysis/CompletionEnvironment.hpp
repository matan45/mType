#pragma once

#include <memory>
#include <string>

namespace environment { class Environment; }

namespace mtype::lsp::analysis
{
    struct CompletionParseResult;

    // MYT-428 — an environment for completing at a CompletionParse, so the
    // classes, interfaces and functions written in the CURRENT text are seen
    // while the document doesn't parse. The document's own environment then
    // holds the last good parse's definitions, or no user classes at all if
    // it never parsed.
    //
    // Built fresh. The current text's definitions, Lombok-synthesised members
    // included, win over `base`'s; `base` contributes the rest (imports,
    // natives, definitions the text no longer has). Under CutAndClose (and
    // MYT-533's LineCut) the text past the caret is gone, so a class `base`
    // already knows keeps `base`'s complete definition and the parse only
    // adds new ones. Works for a parseCurrentText parse too (no placeholder:
    // `parse.path` stays empty).
    //
    // Runs LombokSynthesisPass on `parse.roots` (that AST is the caller's to
    // mutate) and then re-finds `parse.path`, so call it BEFORE resolving a
    // scope from the path, and drop the parse if `parse.path` comes back
    // empty. Never mutates `base` or any definition it holds: the overlay
    // shares them read-only. Null when the build throws.
    std::shared_ptr<environment::Environment> buildCompletionEnvironment(
        CompletionParseResult& parse,
        const std::string& uri,
        const environment::Environment& base);
}
