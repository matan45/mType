#include "MemberCompletionProvider.hpp"

#include "internal/CompletionHelpers.hpp"

#include "../analysis/TypeHierarchy.hpp"

#include "../../../mType/ast/AccessModifier.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"

#include <iterator>
#include <unordered_set>
#include <utility>

namespace mtype::lsp
{
    namespace
    {
        using analysis::FieldHit;
        using analysis::MethodHit;
        using analysis::TypeHierarchy;

        // Who is completing. Mirrors the runtime rule (AccessValidator.cpp):
        // private members are visible only inside their declaring class,
        // protected ones inside that class and its subclasses; top-level code
        // (no enclosing class) sees public members only.
        struct AccessContext
        {
            std::string enclosingClass;
            std::unordered_set<std::string> lineage;  // enclosingClass + ancestors
        };

        AccessContext makeAccessContext(const TypeHierarchy& hierarchy, const std::string& enclosingClass)
        {
            AccessContext context{enclosingClass, {}};
            if (enclosingClass.empty()) return context;
            context.lineage.insert(enclosingClass);
            hierarchy.forEachClass(enclosingClass, [&](const analysis::ClassLink& link) {
                context.lineage.insert(link.cls->getName());
                return true;
            });
            return context;
        }

        bool isAccessible(ast::AccessModifier access, const std::string& owner, const AccessContext& context)
        {
            switch (access) {
                case ast::AccessModifier::PUBLIC:
                    return true;
                case ast::AccessModifier::PROTECTED:
                    return context.lineage.count(owner) > 0;
                case ast::AccessModifier::PRIVATE:
                default:
                    return !context.enclosingClass.empty() && context.enclosingClass == owner;
            }
        }

        // `super` keeps the `extends` clause's generic args ("Box<Int>") so
        // the parent's members render with T substituted; a class without
        // `extends` has the implicit Object as its parent.
        std::string superTypeOf(const TypeHierarchy& hierarchy, const std::string& enclosingClass)
        {
            auto cls = enclosingClass.empty() ? nullptr : hierarchy.findClass(enclosingClass);
            if (!cls) return {};
            if (!cls->hasParentClass()) return hierarchy.parentOf(enclosingClass);
            return cls->getParentClassName();
        }

        // Resolve the receiver's static type (no `?`; generic args only for
        // `super`). `this` / `super` depend on the cursor's enclosing class.
        std::string resolveTargetType(
            DocumentManager* documentManager,
            const TypeHierarchy& hierarchy,
            const std::string& uri,
            const std::string& objectName,
            int line,
            bool isStaticAccess,
            const std::string& enclosingClass)
        {
            if (isStaticAccess) return TypeHierarchy::baseName(objectName);
            if (objectName == "this") return enclosingClass;
            if (objectName == "super") return superTypeOf(hierarchy, enclosingClass);
            return TypeHierarchy::baseName(documentManager->getVariableType(uri, objectName, line));
        }

        CompletionItem buildMethodItem(
            const std::string& uri,
            const std::string& receiver,
            const MethodHit& shown,
            std::size_t overloadCount,
            bool isStaticAccess)
        {
            CompletionItem item;
            item.label = shown.name;
            item.kind = static_cast<int>(CompletionItemKind::Method);
            item.detail = internal::methodHitDetail(shown, overloadCount);
            item.insertText = internal::buildCallSnippet(shown.name, shown.params);
            item.insertTextFormat = internal::kSnippetInsertTextFormat;
            item.filterText = shown.name;
            internal::attachCallCommitChars(item);
            internal::stampResolveData(item, uri,
                                       isStaticAccess ? "static_method" : "method",
                                       shown.owner, shown.name, receiver);
            return item;
        }

        CompletionItem buildFieldItem(
            const std::string& uri,
            const std::string& receiver,
            const FieldHit& field,
            bool isStaticAccess)
        {
            CompletionItem item;
            item.label = field.name;
            item.kind = static_cast<int>(CompletionItemKind::Field);
            item.detail = internal::fieldHitDetail(field);
            item.insertText = field.name;
            item.filterText = field.name;
            internal::stampResolveData(item, uri,
                                       isStaticAccess ? "static_field" : "field",
                                       field.owner, field.name, receiver);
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
            bool isStaticAccess)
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
                items.push_back(buildMethodItem(uri, receiver, *group.front(), group.size(), isStaticAccess));
            }
            return items;
        }

        std::vector<CompletionItem> fieldItems(
            const std::vector<FieldHit>& hits,
            const AccessContext& access,
            const std::string& uri,
            const std::string& receiver,
            bool isStaticAccess)
        {
            std::vector<CompletionItem> items;
            for (const auto& hit : hits) {
                if (!isAccessible(hit.access, hit.owner, access)) continue;
                items.push_back(buildFieldItem(uri, receiver, hit, isStaticAccess));
            }
            return items;
        }
    }

    MemberCompletionProvider::MemberCompletionProvider(DocumentManager* docMgr)
        : documentManager_(docMgr) {}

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
        const std::string varType = resolveTargetType(
            documentManager_, hierarchy, uri, objectName, line, isStaticAccess, enclosingClass);
        if (varType.empty() || !hierarchy.isKnownType(varType)) return {};

        // Member completions for `obj.` / `Class::` are pure with respect to
        // (uri, version, accessKind, varType, enclosingClass) — the enclosing
        // class decides private/protected visibility. The dropdown fires on
        // every keystroke after the trigger, so caching saves the walk.
        const std::string cacheKey = uri + "|v" + std::to_string(doc->version)
            + (isStaticAccess ? "|s|" : "|i|") + varType + "|" + enclosingClass;
        if (auto it = memberCache_.find(cacheKey);
            it != memberCache_.end() && it->second.docVersion == doc->version) {
            return it->second.items;
        }

        const AccessContext access = makeAccessContext(hierarchy, enclosingClass);
        const auto scope = isStaticAccess ? analysis::MemberScope::Static : analysis::MemberScope::Instance;
        auto items = methodItems(hierarchy.methods(varType, scope), access, uri, varType, isStaticAccess);
        auto fields = fieldItems(hierarchy.fields(varType, scope), access, uri, varType, isStaticAccess);
        items.insert(items.end(),
                     std::make_move_iterator(fields.begin()),
                     std::make_move_iterator(fields.end()));

        evictStale(uri, doc->version);
        memberCache_[cacheKey] = MemberCacheEntry{ doc->version, items };
        return items;
    }

    // Drops this uri's entries from older document versions so the cache
    // doesn't grow unbounded across edits.
    void MemberCompletionProvider::evictStale(const std::string& uri, int currentVersion)
    {
        const std::string uriPrefix = uri + "|v";
        for (auto it = memberCache_.begin(); it != memberCache_.end(); ) {
            if (it->first.rfind(uriPrefix, 0) == 0
                && it->second.docVersion != currentVersion) {
                it = memberCache_.erase(it);
            } else {
                ++it;
            }
        }
    }
}
