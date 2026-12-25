#include "CallHierarchyHandler.hpp"
#include "CallHierarchyHandlerInternal.hpp"

#include <optional>
#include <utility>

namespace mtype::lsp {

using namespace callhier;

CallHierarchyHandler::CallHierarchyHandler(
    DocumentManager* docMgr,
    std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex)
    : documentManager_(docMgr)
    , workspaceIndex_(std::move(workspaceIndex)) {}

namespace {

// The item of the declaration whose name (or `constructor` keyword) is at the
// cursor: that overload, not the first one.
std::optional<CallHierarchyItem> declaredItemAt(const Document& doc, const std::string& word, const Position& pos) {
    const auto isAtCursor = [&](const ::errors::SourceLocation& location) {
        return rangeContains(nameTokenRange(&doc, location, word), pos);
    };
    for (const auto* fn : collectFunctionsByName(&doc, word)) {
        if (isAtCursor(fn->getLocation())) return itemForFunction(doc, word, fn->getLocation());
    }
    for (const auto& type : collectTypes(&doc)) {
        for (const auto& method : collectMethodsByName(type, word)) {
            if (isAtCursor(method.location)) return itemForMethod(doc, type, method);
        }
        const auto constructors = collectConstructors(type);
        for (const auto* constructor : constructors) {
            if (word == kConstructorKeyword && isAtCursor(constructor->getLocation())) {
                return itemForConstructor(doc, type, constructor->getLocation());
            }
        }
        // On `Foo` in `class Foo {`: its constructor, if it has an explicit one.
        if (type.name() == word && !constructors.empty() && isAtCursor(type.location())) {
            return itemForConstructor(doc, type, constructors.front()->getLocation());
        }
    }
    return std::nullopt;
}

} // anonymous namespace

std::vector<CallHierarchyItem> CallHierarchyHandler::handlePrepare(const std::string& uri,
                                                                    const Position& position) {
    const Document* doc = documentManager_->getDocument(uri);
    if (!doc) return {};
    const std::string word = documentManager_->getWordAtPosition(uri, position.line, position.character);
    if (word.empty()) return {};

    // Declaration site first; cursor on a declaration's name returns the
    // declaration's own item, never a call-target picker.
    if (auto declared = declaredItemAt(*doc, word, position)) return {std::move(*declared)};

    const AstPath call = callAt(*doc, position, word);
    if (call.empty()) return {};
    std::vector<CallHierarchyItem> items;
    for (auto& called : calledItems(*doc, {call}, *documentManager_, workspaceIndex_.get())) {
        items.push_back(std::move(called.to));
    }
    return items;
}

} // namespace mtype::lsp
