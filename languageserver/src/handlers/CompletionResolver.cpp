#include "CompletionResolver.hpp"

#include "internal/CompletionHelpers.hpp"
#include "internal/MemberVisibility.hpp"

#include "../analysis/TypeHierarchy.hpp"

#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/AnnotationRegistry.hpp"
#include "../../../mType/environment/registry/FunctionRegistry.hpp"

#include <string>
#include <utility>
#include <vector>

namespace mtype::lsp
{
    namespace
    {
        std::string resolveFunctionDocs(
            const environment::Environment& env,
            const std::string& name)
        {
            auto registry = env.getFunctionRegistry();
            if (!registry) return {};
            auto fn = registry->findFunction(name);
            if (!fn) return {};
            std::string returnType = internal::valueTypeToString(fn->getReturnType());
            if (fn->getReturnType() == value::ValueType::OBJECT
                && !fn->getReturnClassName().empty()) {
                returnType = fn->getReturnClassName();
            }
            return "**function** `" + name + "("
                + internal::formatParameters(fn->getParametersWithTypes())
                + "): " + returnType + "`";
        }

        // MYT-425 — walk the hierarchy from the receiver the item was
        // completed on, so inherited, interface and implicit-Object members
        // resolve too (their owner may not be a registered class). Prefer
        // the hit owned by the stamped `owner`.
        // MYT-496 — only the overloads the completing class can see
        // (stamped `enclosing`), the same filter the item list applies, so
        // the "N overloads" count and the shown overload agree with it.
        std::string resolveMethodDocs(
            const environment::Environment& env,
            const std::string& receiver,
            const std::string& owner,
            const std::string& name,
            const std::string& enclosing,
            bool isStatic)
        {
            const analysis::TypeHierarchy hierarchy(env);
            const auto scope = isStatic ? analysis::MemberScope::Static : analysis::MemberScope::Instance;
            const auto access = internal::makeAccessContext(hierarchy, enclosing);
            std::vector<analysis::MethodHit> visible;
            for (auto& hit : hierarchy.methodsNamed(receiver.empty() ? owner : receiver, name, scope)) {
                if (internal::isAccessible(hit.access, hit.owner, access)) visible.push_back(std::move(hit));
            }
            if (visible.empty()) return {};
            const analysis::MethodHit* shown = &visible.front();
            for (const auto& hit : visible) {
                if (hit.owner == owner) { shown = &hit; break; }
            }
            std::string md = std::string("**") + (isStatic ? "static method" : "method")
                + "** `" + internal::methodHitDetail(*shown, visible.size()) + "`";
            if (visible.size() > 1) md += "\n\nMultiple overloads available.";
            return md;
        }

        std::string resolveFieldDocs(
            const environment::Environment& env,
            const std::string& receiver,
            const std::string& owner,
            const std::string& name,
            bool isStatic)
        {
            const analysis::TypeHierarchy hierarchy(env);
            const auto scope = isStatic ? analysis::MemberScope::Static : analysis::MemberScope::Instance;
            auto field = hierarchy.fieldNamed(receiver.empty() ? owner : receiver, name, scope);
            if (!field) return {};
            return std::string("**") + (isStatic ? "static field" : "field")
                + "** `" + internal::fieldHitDetail(*field) + "`";
        }

        std::string resolveAnnotationDocs(
            const environment::Environment& env,
            const std::string& name)
        {
            auto registry = env.getAnnotationRegistry();
            if (!registry || !registry->hasAnnotation(name)) return {};
            return "**annotation** `@" + name + "`";
        }
    }

    CompletionResolver::CompletionResolver(DocumentManager* docMgr)
        : documentManager_(docMgr) {}

    CompletionItem CompletionResolver::resolveCompletion(const CompletionItem& item) const
    {
        CompletionItem resolved = item;

        // Best-effort — if VS Code dropped the `data` blob, or the document
        // closed since the initial response, hand the item back unchanged.
        if (!resolved.data || !resolved.data->is_object()) return resolved;

        const auto& data = *resolved.data;
        if (!data.contains("uri") || !data.contains("kind") || !data.contains("name")) {
            return resolved;
        }

        const std::string uri = data.value("uri", std::string{});
        const std::string kind = data.value("kind", std::string{});
        const std::string owner = data.value("owner", std::string{});
        const std::string receiver = data.value("receiver", std::string{});
        const std::string enclosing = data.value("enclosing", std::string{});
        const std::string name = data.value("name", std::string{});

        auto doc = documentManager_->getDocument(uri);
        if (!doc || !doc->environment) return resolved;
        const auto& env = *doc->environment;

        std::string md;
        if (kind == "function") {
            md = resolveFunctionDocs(env, name);
        } else if (kind == "method" || kind == "static_method") {
            md = resolveMethodDocs(env, receiver, owner, name, enclosing, kind == "static_method");
        } else if (kind == "field" || kind == "static_field") {
            md = resolveFieldDocs(env, receiver, owner, name, kind == "static_field");
        } else if (kind == "annotation") {
            md = resolveAnnotationDocs(env, name);
        }

        if (!md.empty()) resolved.documentation = std::move(md);
        return resolved;
    }
}
