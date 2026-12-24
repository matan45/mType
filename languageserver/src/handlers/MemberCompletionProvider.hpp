#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../DocumentManager.hpp"
#include "../analysis/MemberHits.hpp"
#include "../utils/LSPTypes.hpp"

namespace mtype::lsp::analysis
{
    class TypeHierarchy;
    struct CompletionReceiver;
}

namespace mtype::lsp
{
    struct CompletionContext;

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

        // MYT-428 — the members of `type`, a full spelling ("Box<Int>",
        // "Foo[]", "List<T>") whose generic parameters `typeArgs` binds first
        // (parameter -> concrete spelling, as MethodHit::typeArgs carries
        // them), as visible from `enclosingClass` ("" for top-level code).
        // `context` (optional) supplies the environment of the caret's
        // CompletionParse instead of the document's. Empty for an unknown type.
        std::vector<CompletionItem> getMembersOfType(
            const std::string& uri,
            const std::string& type,
            const analysis::TypeArgMap& typeArgs,
            bool isStatic,
            const std::string& enclosingClass,
            const CompletionContext* context = nullptr);

        // MYT-428 — members of the receiver read off the caret's
        // CompletionParse, typed against that parse's scope and environment.
        // nullopt when the receiver can't be typed, so the caller can choose
        // between an empty list and the general one.
        std::optional<std::vector<CompletionItem>> getReceiverCompletions(
            const std::string& uri,
            const Position& position,
            const analysis::CompletionReceiver& receiver,
            const CompletionContext& context);

        // MYT-718 — the members of the enclosing class that need no `this.` at
        // the caret: own, inherited and Object's in an instance method or
        // constructor, statics anywhere in the class. Empty outside a class.
        std::vector<CompletionItem> getBareMemberCompletions(
            const std::string& uri,
            const Position& position,
            const CompletionContext& context);

        // The line-text fallback, used only when no CompletionParse placed the
        // caret (MYT-428): members of a bare identifier receiver, resolved
        // against the last good parse by line.
        std::vector<CompletionItem> getMemberCompletions(
            const std::string& uri,
            const std::string& objectName,
            int line,
            bool isStaticAccess);

        // MYT-496 — the line-text fallback for a receiver EXPRESSION
        // (`b.get()`, `a[0]`, `h.apple`, `App::a`, `new Foo()`). nullopt when
        // the expression can't be typed, so the caller can fall back.
        std::optional<std::vector<CompletionItem>> getChainedMemberCompletions(
            const std::string& uri,
            const std::string& expressionText,
            const Position& position);

    private:
        struct MemberCacheEntry
        {
            std::uint64_t parseGeneration;
            std::vector<CompletionItem> items;
        };

        // `overlayId` (MYT-428): non-zero when `hierarchy` walks a
        // CompletionContext's own environment rather than the document's, so
        // its members don't share cache entries with the document's.
        std::vector<CompletionItem> completeMembersOf(
            const Document& doc,
            const std::string& uri,
            const analysis::TypeHierarchy& hierarchy,
            const std::string& varType,
            const std::string& enclosingClass,
            bool isStaticAccess,
            std::uint64_t overlayId = 0);
        // MYT-740 — the members of several types (the bounds of a type
        // parameter); a name several of them have is listed for the first.
        std::vector<CompletionItem> completeMembersOfAll(
            const Document& doc,
            const std::string& uri,
            const analysis::TypeHierarchy& hierarchy,
            const std::vector<std::string>& varTypes,
            const std::string& enclosingClass,
            bool isStaticAccess,
            std::uint64_t overlayId = 0);
        void evictStale(const std::string& uri, std::uint64_t currentGeneration);

        DocumentManager* documentManager_;
        std::unordered_map<std::string, MemberCacheEntry> memberCache_;
    };
}
