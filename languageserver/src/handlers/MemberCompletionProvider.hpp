#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../DocumentManager.hpp"
#include "../utils/LSPTypes.hpp"

namespace mtype::lsp::analysis
{
    class TypeHierarchy;
    struct CompletionScope;
}

namespace mtype::lsp
{
    // Member-access completions (`obj.method`, `Class::staticField`): own,
    // inherited, interface and implicit-Object members (MYT-425), filtered
    // by private/protected visibility from the cursor's enclosing class.
    // Owns the per-document result cache because the dropdown fires on
    // every keystroke after the trigger and the hierarchy walk is the
    // same answer until the document is re-parsed (MYT-426: keyed on
    // Document::parseGeneration, since an import change re-parses at the
    // same version).
    //
    // NOT thread-safe: the LSP request loop in MTypeLanguageServer::run
    // is single-threaded; the cache never sees concurrent access. If
    // dispatch ever goes parallel, wrap reads/writes in a mutex.
    class MemberCompletionProvider
    {
    public:
        explicit MemberCompletionProvider(DocumentManager* docMgr);

        // `scope` (MYT-427, optional): the caret's CompletionScope, so a
        // local or parameter receiver resolves with the compiler's scoping
        // against the current text; without it, the last good parse by line.
        std::vector<CompletionItem> getMemberCompletions(
            const std::string& uri,
            const std::string& objectName,
            int line,
            bool isStaticAccess,
            const analysis::CompletionScope* scope = nullptr);

        // MYT-496 — members of a receiver EXPRESSION (`b.get()`, `a[0]`,
        // `h.apple`, `App::a`, `new Foo()`). nullopt when the expression
        // can't be typed, so the caller can fall back.
        std::optional<std::vector<CompletionItem>> getChainedMemberCompletions(
            const std::string& uri,
            const std::string& expressionText,
            const Position& position,
            const analysis::CompletionScope* scope = nullptr);

    private:
        struct MemberCacheEntry
        {
            std::uint64_t parseGeneration;
            std::vector<CompletionItem> items;
        };

        std::vector<CompletionItem> completeMembersOf(
            const Document& doc,
            const std::string& uri,
            const analysis::TypeHierarchy& hierarchy,
            const std::string& varType,
            const std::string& enclosingClass,
            bool isStaticAccess);
        void evictStale(const std::string& uri, std::uint64_t currentGeneration);

        DocumentManager* documentManager_;
        std::unordered_map<std::string, MemberCacheEntry> memberCache_;
    };
}
