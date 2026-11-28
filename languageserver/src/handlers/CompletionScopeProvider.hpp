#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

#include "../analysis/CompletionParse.hpp"
#include "../analysis/CompletionScope.hpp"
#include "../utils/LSPTypes.hpp"

namespace environment { class Environment; }

namespace mtype::lsp
{
    class DocumentManager;
    struct Document;

    // MYT-427 — the caret's completion parse and the scope resolved from it.
    // `scope` borrows `parse.roots`; keep the whole context alive while using
    // either (contextAt hands out a shared_ptr for that).
    struct CompletionContext
    {
        analysis::CompletionParseResult parse;
        analysis::CompletionScope scope;
        // MYT-428 — the environment `scope` was resolved against and member
        // completion types the receiver with: the document's own, or (overlayId
        // != 0) one built from `parse` so classes in the current text are seen.
        std::shared_ptr<environment::Environment> environment;
        std::uint64_t overlayId = 0;
    };

    // Builds and caches the CompletionContext at a caret: one slot per
    // document, keyed on (Document::parseGeneration, line, character) — the
    // generation rather than the version, because didOpen resets the version
    // and an import change re-parses at the same version (MYT-426). A failed
    // parse is cached too, so the member and general completion paths of one
    // request parse at most once. Read-only towards the document, its
    // environment and the server's caches.
    //
    // NOT thread-safe, like MemberCompletionProvider: the LSP request loop is
    // single-threaded.
    class CompletionScopeProvider
    {
    public:
        explicit CompletionScopeProvider(DocumentManager* docMgr);

        // Null when the document isn't open or no completion parse placed the
        // placeholder (the callers then fall back to the pre-MYT-427 paths).
        std::shared_ptr<const CompletionContext> contextAt(const std::string& uri, const Position& position);

    private:
        struct Slot
        {
            std::uint64_t parseGeneration = 0;
            int line = 0;
            int character = 0;
            std::shared_ptr<const CompletionContext> context;  // null: parse failed
        };

        void dropClosedDocuments();
        void attachEnvironment(CompletionContext& context, const Document& doc);

        DocumentManager* documentManager_;
        std::unordered_map<std::string, Slot> slots_;
        // Source of CompletionContext::overlayId: unique per built overlay.
        std::uint64_t overlayCount_ = 0;
    };
}
