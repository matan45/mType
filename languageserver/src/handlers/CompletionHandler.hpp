#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

#include "../utils/LSPTypes.hpp"
#include "../DocumentManager.hpp"
#include "AutoImportCompletionProvider.hpp"
#include "CompletionResolver.hpp"
#include "CompletionScopeProvider.hpp"
#include "MemberCompletionProvider.hpp"
#include "PathCompletionHandler.hpp"

namespace environment
{
    class Environment;
}

namespace mtype::lsp::analysis
{
    class WorkspaceSymbolIndex;
}

namespace mtype::lsp
{
    class ProjectConfigProvider;

    // Top-level completion dispatcher. Routes per-trigger contexts
    // (`.`/`::`, `@`, `extends`/`implements`, generic identifier) to a
    // small set of sub-providers and assembles the final ranked item
    // list. The four sub-providers (`PathCompletionHandler`,
    // `MemberCompletionProvider`, `AutoImportCompletionProvider`,
    // `CompletionResolver`) own their feature-specific state.
    class CompletionHandler
    {
    public:
        // `workspaceIndex` may be null — the auto-import branches degrade
        // to no-ops. Mirrors CodeActionHandler's constructor shape.
        explicit CompletionHandler(
            DocumentManager* docMgr,
            std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex = nullptr);

        std::vector<CompletionItem> handleCompletion(
            const std::string& uri,
            const Position& position);

        // Forwarded to PathCompletionHandler so import-string completions
        // can enumerate `@pkg` aliases.
        void setProjectConfig(std::shared_ptr<ProjectConfigProvider> config);

        CompletionItem resolveCompletion(const CompletionItem& item) const;

    private:
        // Per-context dispatch. Each returns `nullopt` to fall through to
        // the next context; a present value (possibly empty) means "this
        // context took the request and produced its definitive answer."
        // MYT-428 — gated on a member operator before the caret (across
        // lines); the receiver comes from the caret's CompletionParse, the
        // line text being the fallback when no parse placed the caret.
        std::optional<std::vector<CompletionItem>> tryMemberCompletions(
            const std::string& uri,
            const Position& position,
            const std::string& content,
            const std::string& trimmedBefore,
            const std::string& typedPrefix,
            bool followedByOpenParen);
        // The pre-MYT-428 path (MYT-496 chain text, else the identifier
        // before the operator on the caret's line). Unfiltered items.
        std::optional<std::vector<CompletionItem>> textMemberCompletions(
            const std::string& uri,
            const Position& position,
            const std::string& trimmedBefore,
            const std::string& typedPrefix);
        // Fuzzy filter, snippet stripping, replacement edit and sort — the
        // same tail for both member paths.
        std::vector<CompletionItem> finishMemberItems(
            std::vector<CompletionItem> items,
            const Position& position,
            const std::string& typedPrefix,
            bool followedByOpenParen) const;
        std::optional<std::vector<CompletionItem>> tryAnnotationCompletions(
            const std::string& uri,
            const Position& position,
            const std::string& textBeforeCursor) const;
        std::optional<std::vector<CompletionItem>> tryInheritanceCompletions(
            const std::string& uri,
            const Position& position,
            const std::string& textBeforeCursor) const;
        std::vector<CompletionItem> buildGeneralCompletions(
            const std::string& uri,
            const Position& position,
            const std::string& typedPrefix,
            bool followedByOpenParen) const;

        // Primitive keywords + capitalized wrapper classes. The wrapper
        // auto-import enrichment is delegated to AutoImportCompletionProvider.
        // (Pure-static catalogues — keywords/builtins/collections — live
        // as free functions in internal::CompletionHelpers.)
        std::vector<CompletionItem> getTypeCompletions(const std::string& uri) const;
        // MYT-533 — `@`, `extends` and `implements` read the current text's
        // declarations (CompletionScopeProvider::currentTextEnvironment).
        std::vector<CompletionItem> getAnnotationCompletions(const std::string& uri,
                                                             const Position& position) const;

        // Identifier completions: the caret's scope (MYT-427), then the
        // environment's pools (CompletionHandler_Identifiers.cpp).
        std::vector<CompletionItem> getIdentifierCompletions(const std::string& uri,
                                                             const Position& position) const;
        std::vector<CompletionItem> getClassCompletions(const std::string& uri,
                                                        const Position& position) const;
        std::vector<CompletionItem> getInterfaceCompletions(const std::string& uri,
                                                            const Position& position) const;

        // Per-kind sub-helpers for getIdentifierCompletions (kept under
        // the 50-line method cap). `seen` is shared across them so the
        // same symbol isn't surfaced twice across overlapping pools.
        void addScopeItems(std::vector<CompletionItem>& items,
                           const analysis::CompletionScope& scope,
                           std::unordered_set<std::string>& seen) const;
        void addVariableItems(std::vector<CompletionItem>& items,
                              const environment::Environment& env,
                              std::unordered_set<std::string>& seen) const;
        void addFunctionItems(std::vector<CompletionItem>& items,
                              const environment::Environment& env,
                              const std::string& uri,
                              std::uint64_t overlayId,
                              std::unordered_set<std::string>& seen) const;
        void addClassItems(std::vector<CompletionItem>& items,
                           const environment::Environment& env,
                           std::unordered_set<std::string>& seen) const;
        void addInterfaceItems(std::vector<CompletionItem>& items,
                               const environment::Environment& env,
                               std::unordered_set<std::string>& seen) const;

        std::string getLineAtPosition(const std::string& content,
                                      const Position& position) const;

        // Rustc-style Levenshtein filter. Items whose label prefix-matches
        // `typedPrefix` are always kept; others drop if
        // `levenshtein(typedPrefix, label) > max(1, typedPrefix.size()/3)`.
        // A no-op when `typedPrefix` is empty.
        void applyFuzzyFilter(std::vector<CompletionItem>& items,
                              const std::string& typedPrefix) const;

        // Used in every dispatch branch: when the cursor is already
        // immediately followed by `(`, snippet bodies on callable items
        // would produce `name(${1:p})$0()` against the existing paren.
        // Strip the body back to a bare identifier in that case.
        // MUST run before applyReplacementEdit — otherwise the textEdit
        // captures the snippet form.
        void stripCallSnippets(std::vector<CompletionItem>& items,
                               bool followedByOpenParen) const;

        DocumentManager* documentManager_;
        std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex_;
        std::unique_ptr<PathCompletionHandler> pathCompletionHandler_;
        std::unique_ptr<MemberCompletionProvider> memberCompletionProvider_;
        std::unique_ptr<AutoImportCompletionProvider> autoImportProvider_;
        // MYT-427 — the caret's completion parse + scope, shared by the member
        // and general paths of a request. Declared (so constructed) before
        // completionResolver_, which borrows it to find overlays (MYT-533).
        std::unique_ptr<CompletionScopeProvider> scopeProvider_;
        std::unique_ptr<CompletionResolver> completionResolver_;
    };
}
