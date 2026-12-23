// MYT-427 — CompletionHandler's identifier pools (general completion), split
// out of CompletionHandler.cpp to keep both under the 500-line cap: the
// caret's scope (locals and parameters), the enclosing class's members,
// environment variables, functions, classes and interfaces, deduplicated by
// label in that order.

#include "CompletionHandler.hpp"

#include "CompletionScopeProvider.hpp"
#include "MemberCompletionProvider.hpp"
#include "internal/CompletionHelpers.hpp"
#include "internal/ScopeCompletionItems.hpp"

#include "../../../mType/diagnostics/IdentifierEnumerator.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/FunctionRegistry.hpp"
#include "../../../mType/environment/registry/InterfaceRegistry.hpp"

#include <utility>

namespace mtype::lsp
{
    std::vector<CompletionItem> CompletionHandler::getIdentifierCompletions(
        const std::string& uri, const Position& position) const
    {
        std::vector<CompletionItem> items;
        // MYT-533 — the pools come from the current text while it doesn't
        // parse (the caret context's overlay, else parseCurrentText's).
        const auto ref = scopeProvider_->environmentAt(uri, position);
        if (!ref.environment) return items;

        const auto& env = *ref.environment;
        // Shared dedup set so the same name isn't surfaced twice across
        // overlapping pools (variable + class with same casing is rare,
        // but the guard is cheap).
        std::unordered_set<std::string> seen;
        // MYT-427 — the caret's locals and parameters first: they shadow a
        // same-named environment variable (and win the shared `seen`).
        if (const auto context = scopeProvider_->contextAt(uri, position)) {
            addScopeItems(items, context->scope, seen);
            // MYT-718 — then the class's members, which win over a function or
            // a global variable of the same name.
            for (auto& item : memberCompletionProvider_->getBareMemberCompletions(uri, position, *context)) {
                if (seen.insert(item.label).second) items.push_back(std::move(item));
            }
        }
        addVariableItems(items, env, seen);
        addFunctionItems(items, env, uri, ref.overlayId, seen);
        addClassItems(items, env, seen);
        addInterfaceItems(items, env, seen);
        return items;
    }

    void CompletionHandler::addScopeItems(
        std::vector<CompletionItem>& items,
        const analysis::CompletionScope& scope,
        std::unordered_set<std::string>& seen) const
    {
        for (auto& item : internal::scopeBindingItems(scope)) {
            if (seen.insert(item.label).second) items.push_back(std::move(item));
        }
    }

    void CompletionHandler::addVariableItems(
        std::vector<CompletionItem>& items,
        const environment::Environment& env,
        std::unordered_set<std::string>& seen) const
    {
        auto variables = diagnostics::IdentifierEnumerator::visibleVariables(&env);
        for (const auto& name : variables) {
            if (!seen.insert(name).second) continue;
            CompletionItem item;
            item.label = name;
            item.kind = static_cast<int>(CompletionItemKind::Variable);
            item.detail = "variable";
            item.insertText = name;
            items.push_back(std::move(item));
        }
    }

    void CompletionHandler::addFunctionItems(
        std::vector<CompletionItem>& items,
        const environment::Environment& env,
        const std::string& uri,
        std::uint64_t overlayId,
        std::unordered_set<std::string>& seen) const
    {
        auto functions = diagnostics::IdentifierEnumerator::visibleFunctions(&env);
        auto registry = env.getFunctionRegistry();
        for (const auto& name : functions) {
            if (!seen.insert(name).second) continue;
            CompletionItem item;
            item.label = name;
            item.kind = static_cast<int>(CompletionItemKind::Function);
            item.detail = "function";
            item.insertText = name;
            item.filterText = name;
            if (registry) {
                if (auto fn = registry->findFunction(name)) {
                    std::string returnType = internal::valueTypeToString(fn->getReturnType());
                    if (fn->getReturnType() == value::ValueType::OBJECT
                        && !fn->getReturnClassName().empty()) {
                        returnType = fn->getReturnClassName();
                    }
                    const auto& params = fn->getParametersWithTypes();
                    item.detail = name + "(" + internal::formatParameters(params)
                        + "): " + returnType;
                    item.insertText = internal::buildCallSnippet(name, params);
                    item.insertTextFormat = internal::kSnippetInsertTextFormat;
                }
            }
            internal::attachCallCommitChars(item);
            internal::stampResolveData(item, uri, "function", /*owner=*/"", name,
                                       /*receiver=*/{}, /*enclosing=*/{}, overlayId);
            items.push_back(std::move(item));
        }
    }

    void CompletionHandler::addClassItems(
        std::vector<CompletionItem>& items,
        const environment::Environment& env,
        std::unordered_set<std::string>& seen) const
    {
        auto classes = diagnostics::IdentifierEnumerator::visibleClasses(&env);
        for (const auto& name : classes) {
            if (!seen.insert(name).second) continue;
            CompletionItem item;
            item.label = name;
            item.kind = static_cast<int>(CompletionItemKind::Class);
            item.detail = "class";
            item.insertText = name;
            items.push_back(std::move(item));
        }
    }

    void CompletionHandler::addInterfaceItems(
        std::vector<CompletionItem>& items,
        const environment::Environment& env,
        std::unordered_set<std::string>& seen) const
    {
        // Interfaces aren't covered by IdentifierEnumerator; walk the
        // registry directly. Same source the standalone
        // getInterfaceCompletions uses.
        auto interfaceRegistry = env.getInterfaceRegistry();
        if (!interfaceRegistry) return;
        const auto& allInterfaces = interfaceRegistry->getAllInterfaces();
        for (const auto& [name, def] : allInterfaces) {
            if (!seen.insert(name).second) continue;
            CompletionItem item;
            item.label = name;
            item.kind = static_cast<int>(CompletionItemKind::Interface);
            item.detail = "interface";
            item.insertText = name;
            items.push_back(std::move(item));
        }
    }
}
