#pragma once

#include "../DocumentManager.hpp"
#include "../utils/LSPTypes.hpp"

namespace mtype::lsp
{
    class CompletionScopeProvider;

    // Companion for completionItem/resolve. The client echoes the
    // original CompletionItem (with the opaque `data` blob the server
    // stamped during the initial response); we fill in `documentation`
    // derived from the per-document registry without recomputing the
    // whole list. Best-effort — if `data` is missing or the document
    // closed, the item is returned unchanged.
    //
    // MYT-533 — an item completed against an overlay environment (stamped
    // `overlay`, while the document's text didn't parse) resolves against
    // that same environment, found through `overlays` (borrowed; may be
    // null). Once that overlay has been replaced the item comes back
    // unchanged rather than documented from the last good parse.
    class CompletionResolver
    {
    public:
        explicit CompletionResolver(DocumentManager* docMgr,
                                    const CompletionScopeProvider* overlays = nullptr);

        CompletionItem resolveCompletion(const CompletionItem& item) const;

    private:
        DocumentManager* documentManager_;
        const CompletionScopeProvider* overlays_;
    };
}
