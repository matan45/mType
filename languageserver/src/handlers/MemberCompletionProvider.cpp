#include "MemberCompletionProvider.hpp"

#include "CompletionScopeProvider.hpp"
#include "internal/CompletionHelpers.hpp"
#include "internal/MemberVisibility.hpp"

#include "../analysis/CompletionReceiver.hpp"
#include "../analysis/ReceiverExpression.hpp"
#include "../analysis/ReceiverTypeResolver.hpp"
#include "../analysis/TypeHierarchy.hpp"
#include "../analysis/TypeNames.hpp"

#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"

#include <iterator>
#include <string>
#include <unordered_set>
#include <utility>

namespace mtype::lsp
{
    namespace
    {
        using analysis::FieldHit;
        using analysis::MethodHit;
        using analysis::TypeHierarchy;

        using internal::AccessContext;
        using internal::isAccessible;

        // The receiver's static type with its generic arguments and array
        // shape kept (`Box<Int>`, `Foo[]`), so TypeHierarchy binds T and
        // arrays list `length` instead of their element's members (MYT-496).
        // `this` / `super` depend on the cursor's enclosing class.
        std::vector<std::string> resolveTargetTypes(
            const Document& doc,
            const TypeHierarchy& hierarchy,
            const std::string& objectName,
            int line,
            bool isStaticAccess,
            const std::string& enclosingClass)
        {
            if (isStaticAccess) return {TypeHierarchy::baseName(objectName)};
            if (objectName == "this") return {enclosingClass};
            if (objectName == "super") return {hierarchy.superTypeOf(enclosingClass)};
            if (!doc.isParsed) return {};
            const ReceiverTypeResolver resolver(doc.environment, &doc.ast, line, /*cursorCol*/ 0);
            // MYT-533 — `item.` on a `T item` lists the bounds' members.
            return resolver.memberTypeNames(resolver.lookupVariableType(objectName));
        }

        CompletionItem buildMethodItem(
            const std::string& uri,
            const std::string& receiver,
            const std::string& enclosingClass,
            const MethodHit& shown,
            std::size_t overloadCount,
            bool isStaticAccess,
            std::uint64_t overlayId)
        {
            CompletionItem item;
            item.label = shown.name;
            item.kind = static_cast<int>(CompletionItemKind::Method);
            item.detail = internal::methodHitDetail(shown, overloadCount);
            item.insertText = internal::buildCallSnippet(shown.name, shown.params);
            item.insertTextFormat = internal::kSnippetInsertTextFormat;
            item.filterText = shown.name;
            item.hierarchyDepth = shown.depth;
            internal::attachCallCommitChars(item);
            internal::stampResolveData(item, uri,
                                       isStaticAccess ? "static_method" : "method",
                                       shown.owner, shown.name, receiver, enclosingClass, overlayId);
            return item;
        }

        CompletionItem buildFieldItem(
            const std::string& uri,
            const std::string& receiver,
            const FieldHit& field,
            bool isStaticAccess,
            std::uint64_t overlayId)
        {
            CompletionItem item;
            item.label = field.name;
            item.kind = static_cast<int>(CompletionItemKind::Field);
            item.detail = internal::fieldHitDetail(field);
            item.insertText = field.name;
            item.filterText = field.name;
            item.hierarchyDepth = field.depth;
            internal::stampResolveData(item, uri,
                                       isStaticAccess ? "static_field" : "field",
                                       field.owner, field.name, receiver, /*enclosing=*/{}, overlayId);
            return item;
        }

        // One item per method name. Hits arrive most-derived first with
        // overrides already collapsed, so the first visible overload is the
        // one an override "owns"; its detail and snippet represent the group.
        std::vector<CompletionItem> methodItems(
            const std::vector<MethodHit>& hits,
            const AccessContext& access,
            const std::string& uri,
            const std::string& receiver,
            bool isStaticAccess,
            std::uint64_t overlayId)
        {
            std::vector<std::string> names;
            std::unordered_map<std::string, std::vector<const MethodHit*>> visibleByName;
            for (const auto& hit : hits) {
                if (!isAccessible(hit.access, hit.owner, access)) continue;
                auto& group = visibleByName[hit.name];
                if (group.empty()) names.push_back(hit.name);
                group.push_back(&hit);
            }

            std::vector<CompletionItem> items;
            items.reserve(names.size());
            for (const auto& name : names) {
                const auto& group = visibleByName[name];
                items.push_back(buildMethodItem(uri, receiver, access.enclosingClass,
                                                *group.front(), group.size(), isStaticAccess, overlayId));
            }
            return items;
        }

        std::vector<CompletionItem> fieldItems(
            const std::vector<FieldHit>& hits,
            const AccessContext& access,
            const std::string& uri,
            const std::string& receiver,
            bool isStaticAccess,
            std::uint64_t overlayId)
        {
            std::vector<CompletionItem> items;
            for (const auto& hit : hits) {
                if (!isAccessible(hit.access, hit.owner, access)) continue;
                items.push_back(buildFieldItem(uri, receiver, hit, isStaticAccess, overlayId));
            }
            return items;
        }
    }

    MemberCompletionProvider::MemberCompletionProvider(DocumentManager* docMgr)
        : documentManager_(docMgr) {}

    std::vector<CompletionItem> MemberCompletionProvider::getMembersOfType(
        const std::string& uri,
        const std::string& type,
        const analysis::TypeArgMap& typeArgs,
        bool isStatic,
        const std::string& enclosingClass,
        const CompletionContext* context)
    {
        auto doc = documentManager_->getDocument(uri);
        if (!doc) return {};
        const auto env = context && context->environment ? context->environment : doc->environment;
        if (!env) return {};

        const TypeHierarchy hierarchy(*env);
        return completeMembersOf(*doc, uri, hierarchy, analysis::substituteTypeName(type, typeArgs),
                                 enclosingClass, isStatic, context ? context->overlayId : 0);
    }

    std::optional<std::vector<CompletionItem>> MemberCompletionProvider::getReceiverCompletions(
        const std::string& uri,
        const Position& position,
        const analysis::CompletionReceiver& receiver,
        const CompletionContext& context)
    {
        auto doc = documentManager_->getDocument(uri);
        if (!doc) return std::nullopt;
        const auto env = context.environment ? context.environment : doc->environment;
        if (!env) return std::nullopt;

        // MYT-428 — the receiver node comes from the caret's own parse, so it
        // is typed against that parse's scope, and `this` / `super` and the
        // access context use its exact enclosing class rather than a regex.
        const ReceiverTypeResolver resolver(env, &context.parse.roots,
                                            position.line, position.character, &context.scope);
        const auto types = analysis::receiverTypeNames(receiver, resolver);
        if (types.empty() || types.front().empty()) return std::nullopt;

        const auto* cls = context.scope.enclosingClass;
        return completeMembersOfAll(*doc, uri, TypeHierarchy(*env), types,
                                    cls ? cls->getClassName() : std::string{}, receiver.isStatic, context.overlayId);
    }

    std::vector<CompletionItem> MemberCompletionProvider::getBareMemberCompletions(
        const std::string& uri,
        const Position& position,
        const CompletionContext& context)
    {
        std::vector<CompletionItem> items;
        const auto* cls = context.scope.enclosingClass;
        if (!cls) return items;
        const ReceiverTypeResolver resolver(context.environment, &context.parse.roots,
                                            position.line, position.character, &context.scope);
        for (const auto& [type, isStatic] : resolver.bareMemberSources()) {
            auto members = getMembersOfType(uri, type, /*typeArgs*/ {}, isStatic, cls->getClassName(), &context);
            items.insert(items.end(), std::make_move_iterator(members.begin()),
                         std::make_move_iterator(members.end()));
        }
        return items;
    }

    std::vector<CompletionItem> MemberCompletionProvider::getMemberCompletions(
        const std::string& uri,
        const std::string& objectName,
        int line,
        bool isStaticAccess)
    {
        auto doc = documentManager_->getDocument(uri);
        if (!doc || !doc->environment) return {};

        // MYT-425 — own, inherited, interface and Object members, resolved
        // by name through TypeHierarchy (the LSP never links parents).
        const TypeHierarchy hierarchy(*doc->environment);
        const std::string enclosingClass = internal::inferEnclosingClass(doc->content, line);
        const auto varTypes = resolveTargetTypes(
            *doc, hierarchy, objectName, line, isStaticAccess, enclosingClass);
        return completeMembersOfAll(*doc, uri, hierarchy, varTypes, enclosingClass, isStaticAccess);
    }

    std::optional<std::vector<CompletionItem>> MemberCompletionProvider::getChainedMemberCompletions(
        const std::string& uri,
        const std::string& expressionText,
        const Position& position)
    {
        auto doc = documentManager_->getDocument(uri);
        if (!doc || !doc->environment) return std::nullopt;

        // MYT-496 — `b.get().`, `apples[0].`, `h.apple.`: type the receiver
        // expression the way hover does (ReceiverTypeResolver), against the
        // last good parse.
        const auto varTypes = analysis::resolveReceiverExpressionTypes(
            expressionText, doc->environment, doc->isParsed ? &doc->ast : nullptr,
            position.line, position.character, /*scope*/ nullptr);
        if (varTypes.empty() || varTypes.front().empty()) return std::nullopt;

        const TypeHierarchy hierarchy(*doc->environment);
        const std::string enclosingClass = internal::inferEnclosingClass(doc->content, position.line);
        return completeMembersOfAll(*doc, uri, hierarchy, varTypes, enclosingClass, /*isStaticAccess*/ false);
    }

    std::vector<CompletionItem> MemberCompletionProvider::completeMembersOfAll(
        const Document& doc,
        const std::string& uri,
        const TypeHierarchy& hierarchy,
        const std::vector<std::string>& varTypes,
        const std::string& enclosingClass,
        bool isStaticAccess,
        std::uint64_t overlayId)
    {
        std::vector<CompletionItem> items;
        std::unordered_set<std::string> offered;
        for (const auto& varType : varTypes) {
            for (auto& item : completeMembersOf(doc, uri, hierarchy, varType, enclosingClass, isStaticAccess,
                                                overlayId)) {
                if (offered.insert(std::to_string(item.kind) + item.label).second) items.push_back(std::move(item));
            }
        }
        return items;
    }

    std::vector<CompletionItem> MemberCompletionProvider::completeMembersOf(
        const Document& doc,
        const std::string& uri,
        const TypeHierarchy& hierarchy,
        const std::string& varType,
        const std::string& enclosingClass,
        bool isStaticAccess,
        std::uint64_t overlayId)
    {
        if (varType.empty() || !hierarchy.isKnownType(varType)) return {};

        // Member completions for `obj.` / `Class::` are pure with respect to
        // (uri, parse, environment, accessKind, varType, enclosingClass) — the
        // enclosing class decides private/protected visibility, and varType
        // carries its generic arguments, so `Box<Int>` and `Box<String>` don't
        // share an entry. The parse generation, not the version, keys the
        // entry: a re-parse after an imported file changed keeps the version
        // but has fresh members (MYT-426). A completion context's own
        // environment (MYT-428) is a different answer for the same
        // generation. The dropdown fires on every keystroke after the
        // trigger, so caching saves the walk.
        const std::string cacheKey = uri + "|g" + std::to_string(doc.parseGeneration)
            + (overlayId != 0 ? "|o" + std::to_string(overlayId) : std::string{})
            + (isStaticAccess ? "|s|" : "|i|") + varType + "|" + enclosingClass;
        if (auto it = memberCache_.find(cacheKey);
            it != memberCache_.end() && it->second.parseGeneration == doc.parseGeneration) {
            return it->second.items;
        }

        const AccessContext access = internal::makeAccessContext(hierarchy, enclosingClass);
        const auto scope = isStaticAccess ? analysis::MemberScope::Static : analysis::MemberScope::Instance;
        // MYT-533 — stamped with the overlay id so resolve documents each
        // item from the environment it was listed from.
        auto items = methodItems(hierarchy.methods(varType, scope), access, uri, varType, isStaticAccess, overlayId);
        auto fields = fieldItems(hierarchy.fields(varType, scope), access, uri, varType, isStaticAccess, overlayId);
        items.insert(items.end(),
                     std::make_move_iterator(fields.begin()),
                     std::make_move_iterator(fields.end()));

        evictStale(uri, doc.parseGeneration);
        memberCache_[cacheKey] = MemberCacheEntry{ doc.parseGeneration, items };
        return items;
    }

    // Drops this uri's entries from older parses so the cache doesn't grow
    // unbounded across edits.
    void MemberCompletionProvider::evictStale(const std::string& uri, std::uint64_t currentGeneration)
    {
        const std::string uriPrefix = uri + "|g";
        for (auto it = memberCache_.begin(); it != memberCache_.end(); ) {
            if (it->first.rfind(uriPrefix, 0) == 0
                && it->second.parseGeneration != currentGeneration) {
                it = memberCache_.erase(it);
            } else {
                ++it;
            }
        }
    }
}
