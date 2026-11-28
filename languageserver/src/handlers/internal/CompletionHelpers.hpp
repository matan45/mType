#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../../utils/LSPTypes.hpp"
#include "../../analysis/MemberHits.hpp"
#include "../../analysis/WorkspaceSymbolIndex.hpp"
#include "../../../../mType/value/ParameterType.hpp"

namespace mtype::lsp::internal
{
    constexpr int kSnippetInsertTextFormat = 2;

    // Priority + sort helpers.
    int kindPriority(int kind);
    int matchPriority(const CompletionItem& item, const std::string& typedPrefix);
    bool isAutoImportItem(const CompletionItem& item);
    int completionPriority(const CompletionItem& item, const std::string& typedPrefix);
    void applySortText(std::vector<CompletionItem>& items, const std::string& typedPrefix);
    void sortCompletions(std::vector<CompletionItem>& items, const std::string& typedPrefix);
    void applyReplacementEdit(std::vector<CompletionItem>& items,
                              const Position& position,
                              const std::string& typedPrefix);

    // Completion-item formatting.
    CompletionItemKind workspaceKindToCompletionKind(analysis::WorkspaceSymbolKind kind);
    std::string formatParameters(
        const std::vector<std::pair<std::string, value::ParameterType>>& params);
    std::string valueTypeToString(value::ValueType type);
    // MYT-425 — `<access> [static ]Owner.name(Type p, ...): Ret[ (N overloads)]`
    // over a hierarchy hit, so inherited / interface / Object members render
    // with their declaring owner and substituted generic types.
    std::string methodHitDetail(const analysis::MethodHit& hit, std::size_t overloadCount);
    // `<access> [static ]Owner field: Type`
    std::string fieldHitDetail(const analysis::FieldHit& hit);

    // Snippet + item-metadata helpers.
    std::string buildCallSnippet(
        const std::string& name,
        const std::vector<std::pair<std::string, value::ParameterType>>& params);
    // Same snippet from (name, display type) pairs — MethodHit::params.
    std::string buildCallSnippet(
        const std::string& name,
        const std::vector<std::pair<std::string, std::string>>& params);
    bool cursorFollowedByOpenParen(const std::string& textAfterCursor);
    // `receiver` (optional) is the static type the member was completed on;
    // completionItem/resolve walks the hierarchy from it, since `owner` may
    // be an interface or the implicit Object. `enclosing` (optional, MYT-496)
    // is the class the completion ran in, so resolve applies the same
    // private/protected visibility as the item list. `overlayId` (MYT-533;
    // 0: the document's own environment) names the overlay environment the
    // item was completed against, so resolve documents it from that one.
    void stampResolveData(CompletionItem& item,
                          const std::string& uri,
                          const std::string& kind,
                          const std::string& owner,
                          const std::string& name,
                          const std::string& receiver = {},
                          const std::string& enclosing = {},
                          std::uint64_t overlayId = 0);
    void attachCallCommitChars(CompletionItem& item);
    bool isCallableKind(int kind);

    // Context detection. `inferEnclosingClass` doesn't recognise braces
    // inside string literals or comments — the brace-counter is a text
    // scan, not a lexer pass. Documented caveat at the implementation.
    bool textEndsInAnnotationTrigger(const std::string& text, std::string& outPartial);
    bool textEndsInInheritanceKeyword(const std::string& text,
                                      const char* keyword,
                                      std::string& outPartial);
    std::string inferEnclosingClass(const std::string& content, int targetLine);

    // Stateless completion catalogues. These don't depend on the document
    // environment, so they live alongside the other helpers rather than
    // as CompletionHandler members.
    std::vector<CompletionItem> keywordCompletions();
    std::vector<CompletionItem> templateSnippetCompletions();
    std::vector<CompletionItem> builtinCompletions();
    std::vector<CompletionItem> collectionCompletions();
}
