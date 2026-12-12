#include "CompletionHandler.hpp"

#include "internal/CompletionHelpers.hpp"
#include "internal/MemberReceiverText.hpp"

#include "../utils/ProjectConfigProvider.hpp"
#include "../analysis/CompletionParse.hpp"
#include "../analysis/CompletionReceiver.hpp"
#include "../analysis/WorkspaceSymbolIndex.hpp"
#include "../../../mType/diagnostics/IdentifierEnumerator.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/AnnotationRegistry.hpp"
#include "../../../mType/util/EditDistance.hpp"
#include "../../../mType/util/TokenExtraction.hpp"

#include "../utils/SourceSegmenter.hpp"
#include "../utils/StringUtils.hpp"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <optional>
#include <sstream>
#include <utility>

namespace mtype::lsp
{
    namespace
    {
        // Splits the current line into the substring before the cursor
        // and the substring after. Bounds-checks the cursor against the
        // line length so callers can pass either an end-of-line cursor
        // or one past EOL without a substr OOB.
        std::pair<std::string, std::string> splitLineAtCursor(
            const std::string& currentLine, const Position& position)
        {
            const auto len = static_cast<int>(currentLine.length());
            const int col = std::min(position.character, len);
            return {
                currentLine.substr(0, col),
                position.character < len ? currentLine.substr(position.character) : std::string{}
            };
        }

        // Trims trailing whitespace from `text` in place.
        void trimTrailingWhitespace(std::string& text)
        {
            while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
                text.pop_back();
            }
        }

        // MYT-533 — the caret sits inside a string literal or a comment (an
        // interpolation hole `$"{…}"` is code). A position past the text
        // counts as code, as it always has.
        bool caretInStringOrComment(const std::string& content, const Position& position)
        {
            const auto caret = analysis::caretOffset(content, position.line, position.character);
            return caret && utils::segmentKindAt(content, *caret) != utils::SegmentKind::Code;
        }
    }

    CompletionHandler::CompletionHandler(
        DocumentManager* docMgr,
        std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex)
        : documentManager_(docMgr),
          workspaceIndex_(std::move(workspaceIndex)),
          pathCompletionHandler_(std::make_unique<PathCompletionHandler>(docMgr)),
          memberCompletionProvider_(std::make_unique<MemberCompletionProvider>(docMgr)),
          autoImportProvider_(std::make_unique<AutoImportCompletionProvider>(docMgr, workspaceIndex_)),
          scopeProvider_(std::make_unique<CompletionScopeProvider>(docMgr)),
          completionResolver_(std::make_unique<CompletionResolver>(docMgr, scopeProvider_.get())) {}

    void CompletionHandler::setProjectConfig(std::shared_ptr<ProjectConfigProvider> config)
    {
        // MYT-441 — auto-import spells imports through the project's aliases too.
        autoImportProvider_->setProjectConfig(config);
        pathCompletionHandler_->setProjectConfig(std::move(config));
    }

    CompletionItem CompletionHandler::resolveCompletion(const CompletionItem& item) const
    {
        return completionResolver_->resolveCompletion(item);
    }

    std::vector<CompletionItem> CompletionHandler::handleCompletion(
        const std::string& uri, const Position& position)
    {
        auto pathItems = pathCompletionHandler_->getPathCompletions(uri, position);
        if (!pathItems.empty()) return pathItems;

        auto doc = documentManager_->getDocument(uri);
        if (!doc) return {};
        // MYT-533 — import-path strings were completed above; nothing else
        // completes inside a string or a comment (members, `@`, the general
        // list): a definitive empty answer, not a fall-through.
        if (caretInStringOrComment(doc->content, position)) return {};

        const std::string currentLine = getLineAtPosition(doc->content, position);
        const auto [textBeforeCursor, textAfterCursor] = splitLineAtCursor(currentLine, position);
        const std::string typedPrefix =
            util::extractIdentifierTokenBefore(currentLine, position.character);
        const bool followedByOpenParen = internal::cursorFollowedByOpenParen(textAfterCursor);

        std::string trimmedBefore = textBeforeCursor;
        trimTrailingWhitespace(trimmedBefore);

        if (auto items = tryMemberCompletions(uri, position, doc->content, trimmedBefore,
                                              typedPrefix, followedByOpenParen)) {
            return std::move(*items);
        }
        if (auto items = tryAnnotationCompletions(uri, position, textBeforeCursor)) {
            return std::move(*items);
        }
        if (auto items = tryInheritanceCompletions(uri, position, textBeforeCursor)) {
            return std::move(*items);
        }
        return buildGeneralCompletions(uri, position, typedPrefix, followedByOpenParen);
    }

    std::optional<std::vector<CompletionItem>> CompletionHandler::tryMemberCompletions(
        const std::string& uri, const Position& position, const std::string& content,
        const std::string& trimmedBefore, const std::string& typedPrefix,
        bool followedByOpenParen)
    {
        const auto caret = analysis::caretOffset(content, position.line, position.character);
        const auto op = caret ? internal::memberOperatorBeforeCaret(content, *caret) : std::nullopt;
        if (!op) return std::nullopt;

        // MYT-428 — the caret's CompletionParse has already delimited the
        // receiver, whatever expression it is and however many lines it
        // spans; the AST, not the line text, decides it is a member position.
        std::optional<std::vector<CompletionItem>> items;
        if (const auto context = scopeProvider_->contextAt(uri, position)) {
            const auto receiver = analysis::completionReceiverOf(context->parse.placeholder());
            if (!receiver) return std::nullopt;
            items = memberCompletionProvider_->getReceiverCompletions(uri, position, *receiver, *context);
            if (!items && op->receiverEndsInIdentifier) items.emplace();
        } else {
            items = textMemberCompletions(uri, position, trimmedBefore, typedPrefix);
        }
        if (!items) return std::nullopt;
        return finishMemberItems(std::move(*items), position, typedPrefix, followedByOpenParen);
    }

    std::optional<std::vector<CompletionItem>> CompletionHandler::textMemberCompletions(
        const std::string& uri, const Position& position,
        const std::string& trimmedBefore, const std::string& typedPrefix)
    {
        auto match = internal::findMemberOperator(trimmedBefore, typedPrefix);
        if (!match) return std::nullopt;

        // MYT-496 — a chain receiver (`b.get().`, `a[0].`, `h.apple.`) is
        // typed as an expression; if that fails, the bare identifier right
        // before the operator is the pre-MYT-496 fallback.
        const auto receiver = internal::receiverBeforeOperator(
            match->trimmed, match->operatorPos, match->isStaticAccess);
        if (!receiver.chainText.empty()) {
            if (auto chained = memberCompletionProvider_->getChainedMemberCompletions(
                    uri, receiver.chainText, position)) {
                return chained;
            }
        }
        if (receiver.identifier.empty()) return std::nullopt;
        return memberCompletionProvider_->getMemberCompletions(
            uri, receiver.identifier, position.line, match->isStaticAccess);
    }

    std::vector<CompletionItem> CompletionHandler::finishMemberItems(
        std::vector<CompletionItem> items, const Position& position,
        const std::string& typedPrefix, bool followedByOpenParen) const
    {
        applyFuzzyFilter(items, typedPrefix);
        stripCallSnippets(items, followedByOpenParen);
        internal::applyReplacementEdit(items, position, typedPrefix);
        internal::sortCompletions(items, typedPrefix);
        return items;
    }

    std::optional<std::vector<CompletionItem>> CompletionHandler::tryAnnotationCompletions(
        const std::string& uri, const Position& position,
        const std::string& textBeforeCursor) const
    {
        std::string partial;
        if (!internal::textEndsInAnnotationTrigger(textBeforeCursor, partial)) {
            return std::nullopt;
        }
        auto annotations = getAnnotationCompletions(uri, position);
        applyFuzzyFilter(annotations, partial);
        internal::applyReplacementEdit(annotations, position, partial);
        internal::sortCompletions(annotations, partial);
        return annotations;
    }

    std::optional<std::vector<CompletionItem>> CompletionHandler::tryInheritanceCompletions(
        const std::string& uri, const Position& position,
        const std::string& textBeforeCursor) const
    {
        std::string partial;
        if (internal::textEndsInInheritanceKeyword(textBeforeCursor, "implements", partial)) {
            auto interfaces = getInterfaceCompletions(uri, position);
            applyFuzzyFilter(interfaces, partial);
            internal::applyReplacementEdit(interfaces, position, partial);
            internal::sortCompletions(interfaces, partial);
            return interfaces;
        }
        if (internal::textEndsInInheritanceKeyword(textBeforeCursor, "extends", partial)) {
            auto classes = getClassCompletions(uri, position);
            applyFuzzyFilter(classes, partial);
            internal::applyReplacementEdit(classes, position, partial);
            internal::sortCompletions(classes, partial);
            return classes;
        }
        return std::nullopt;
    }

    std::vector<CompletionItem> CompletionHandler::buildGeneralCompletions(
        const std::string& uri, const Position& position,
        const std::string& typedPrefix, bool followedByOpenParen) const
    {
        std::vector<CompletionItem> items;

        auto append = [&items](std::vector<CompletionItem> src) {
            items.insert(items.end(),
                std::make_move_iterator(src.begin()),
                std::make_move_iterator(src.end()));
        };
        append(internal::keywordCompletions());
        append(internal::templateSnippetCompletions());
        append(getTypeCompletions(uri));
        append(internal::builtinCompletions());
        append(internal::collectionCompletions());
        append(getIdentifierCompletions(uri, position));

        // Filter the in-scope pool before adding auto-import items so
        // workspace matches aren't fighting in-scope matches for the
        // same typed prefix.
        applyFuzzyFilter(items, typedPrefix);

        auto autoImports = autoImportProvider_->getAutoImportCompletions(uri, typedPrefix, items);
        items.insert(items.end(), autoImports.begin(), autoImports.end());

        stripCallSnippets(items, followedByOpenParen);
        internal::applyReplacementEdit(items, position, typedPrefix);
        internal::sortCompletions(items, typedPrefix);
        return items;
    }

    std::string CompletionHandler::getLineAtPosition(
        const std::string& content, const Position& position) const
    {
        std::istringstream stream(content);
        std::string line;
        int currentLine = 0;
        while (std::getline(stream, line) && currentLine < position.line) {
            ++currentLine;
        }
        return currentLine == position.line ? line : std::string{};
    }

    void CompletionHandler::applyFuzzyFilter(
        std::vector<CompletionItem>& items, const std::string& typedPrefix) const
    {
        if (typedPrefix.empty()) return;

        const int budget = std::max(1, static_cast<int>(typedPrefix.size()) / 3);
        const std::string loweredPrefix = utils::toLowerAscii(typedPrefix);
        items.erase(std::remove_if(items.begin(), items.end(),
            [&loweredPrefix, budget](const CompletionItem& item) {
                const std::string loweredLabel = utils::toLowerAscii(item.label);
                // Keep prefix matches unconditionally — VS Code will
                // re-score them and put them at the top of the list.
                if (loweredLabel.rfind(loweredPrefix, 0) == 0) return false;
                return util::levenshtein(loweredPrefix, loweredLabel, budget) > budget;
            }),
            items.end());
    }

    void CompletionHandler::stripCallSnippets(
        std::vector<CompletionItem>& items, bool followedByOpenParen) const
    {
        if (!followedByOpenParen) return;
        for (auto& item : items) {
            if (!internal::isCallableKind(item.kind)) continue;
            if (item.insertTextFormat.value_or(1) != internal::kSnippetInsertTextFormat) continue;
            item.insertText = item.label;
            item.insertTextFormat.reset();
        }
    }

    std::vector<CompletionItem> CompletionHandler::getTypeCompletions(
        const std::string& uri) const
    {
        std::vector<CompletionItem> items;

        // Lowercase keywords are true built-ins — never need an import.
        static const std::vector<std::string> kPrimitives = {
            "int", "float", "string", "bool", "void"
        };
        for (const auto& type : kPrimitives) {
            CompletionItem item;
            item.label = type;
            item.kind = static_cast<int>(CompletionItemKind::Class);
            item.detail = "primitive type";
            item.insertText = type;
            items.push_back(std::move(item));
        }

        // Capitalized wrappers are real classes in lib/primitives/*.mt.
        // Surface them unconditionally; AutoImportCompletionProvider
        // attaches an Auto-import edit when the wrapper isn't already
        // in scope and the workspace index can resolve it.
        static const std::vector<std::string> kWrappers = {
            "Int", "Float", "String", "Bool", "Promise"
        };
        for (const auto& wrapper : kWrappers) {
            CompletionItem item;
            item.label = wrapper;
            item.kind = static_cast<int>(CompletionItemKind::Class);
            item.detail = "wrapper type";
            item.insertText = wrapper;
            item.filterText = wrapper;
            autoImportProvider_->enrichWithWrapperImport(item, wrapper, uri);
            items.push_back(std::move(item));
        }
        return items;
    }

    std::vector<CompletionItem> CompletionHandler::getAnnotationCompletions(
        const std::string& uri, const Position& position) const
    {
        std::vector<CompletionItem> items;
        const auto env = scopeProvider_->currentTextEnvironment(uri, position.line);
        if (!env.environment) return items;

        auto registry = env.environment->getAnnotationRegistry();
        if (!registry) return items;

        // Built-ins (Override / Script / EntryPoint / Throw / Retention /
        // Target / Inherited) are pre-registered by BuiltInAnnotations at
        // Environment::initialize, so a single registry walk covers both
        // built-ins and the user-declared annotations SymbolRegistrationVisitor
        // registers (MYT-533).
        const auto names = registry->getAllItemNames();
        items.reserve(names.size());
        for (const auto& name : names) {
            CompletionItem item;
            item.label = name;
            item.kind = static_cast<int>(CompletionItemKind::Reference);
            item.detail = "annotation";
            item.insertText = name;
            item.filterText = name;
            internal::stampResolveData(item, uri, "annotation", /*owner=*/"", name,
                                       /*receiver=*/{}, /*enclosing=*/{}, env.overlayId);
            items.push_back(std::move(item));
        }
        return items;
    }

    std::vector<CompletionItem> CompletionHandler::getClassCompletions(
        const std::string& uri, const Position& position) const
    {
        std::vector<CompletionItem> items;
        const auto env = scopeProvider_->currentTextEnvironment(uri, position.line);
        if (!env.environment) return items;

        auto classNames =
            diagnostics::IdentifierEnumerator::visibleClasses(env.environment.get());
        for (const auto& className : classNames) {
            CompletionItem item;
            item.label = className;
            item.kind = static_cast<int>(CompletionItemKind::Class);
            item.detail = "class";
            item.insertText = className;
            items.push_back(std::move(item));
        }
        return items;
    }

    std::vector<CompletionItem> CompletionHandler::getInterfaceCompletions(
        const std::string& uri, const Position& position) const
    {
        std::vector<CompletionItem> items;
        const auto env = scopeProvider_->currentTextEnvironment(uri, position.line);
        if (!env.environment) return items;

        // Route through IdentifierEnumerator so the visibility rules match
        // getClassCompletions / getIdentifierCompletions exactly.
        auto interfaceNames =
            diagnostics::IdentifierEnumerator::visibleInterfaces(env.environment.get());
        for (const auto& interfaceName : interfaceNames) {
            CompletionItem item;
            item.label = interfaceName;
            item.kind = static_cast<int>(CompletionItemKind::Interface);
            item.detail = "interface";
            item.insertText = interfaceName;
            items.push_back(std::move(item));
        }
        return items;
    }
}
