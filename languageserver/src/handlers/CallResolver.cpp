#include "CallResolver.hpp"

#include "../analysis/DeclarationAtCursor.hpp"
#include "../analysis/ReceiverTypeResolver.hpp"
#include "../analysis/ScopeResolver.hpp"
#include "../analysis/TypeHierarchy.hpp"
#include "../analysis/TypeNames.hpp"
#include "../analysis/WorkspaceTypeGraph.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/InterfaceDefinition.hpp"

#include <unordered_set>
#include <utility>

namespace mtype::lsp::callhier {

using analysis::TypeHierarchy;

std::optional<ResolvedTarget> declarationAt(const Document& doc, const Position& pos) {
    if (!doc.tokenOffsets) return std::nullopt;
    const std::size_t at = analysis::identifierTokenAt(doc.tokens, pos.line, pos.character);
    if (at == analysis::kNoToken || analysis::functionKeywordBefore(doc.tokens, at) == analysis::kNoToken) {
        return std::nullopt;
    }
    if (const auto method = analysis::methodDeclarationAt(doc.tokens, *doc.tokenOffsets, pos.line, pos.character)) {
        return ResolvedTarget{kKindMethod, method->owner, method->name, method->isStatic};
    }
    return ResolvedTarget{kKindFunction, "", doc.tokenOffsets->text(doc.tokens[at]), false};
}

CallResolver::CallResolver(const DocumentManager& documents, const std::vector<std::string>& uris,
                           const analysis::WorkspaceTypeGraph* graph)
    : documents_(documents), graph_(graph)
{
    for (const auto& uri : uris) {
        for (const auto& type : collectTypes(documents.getDocument(uri))) {
            const DeclaredType declared{type, uri};
            types_.emplace(type.name(), declared);
            std::unordered_set<std::string> names;
            for (const auto& method : type.methods()) {
                if (names.insert(method.name).second) typesByMethod_[method.name].push_back(declared);
            }
        }
    }
}

CallResolver::DeclaredType CallResolver::findType(const std::string& name) const {
    const auto it = types_.find(name);
    return it != types_.end() ? it->second : DeclaredType{};
}

std::vector<ResolvedTarget> CallResolver::resolve(const Document& doc, const AstPath& path,
                                                  analysis::ScopeResolver& scopes) const {
    const auto* call = path.back();
    if (auto* function = dynamic_cast<const nf::FunctionCallNode*>(call)) return functionCall(doc, path, *function, scopes);
    if (auto* inherited = dynamic_cast<const nc::SuperMethodCallNode*>(call)) return superCall(doc, path, *inherited);
    if (auto* method = dynamic_cast<const nc::MethodCallNode*>(call)) return instanceCall(doc, path, *method, scopes);
    const std::string constructed = calledName(path);
    if (constructed.empty()) return {};
    return {{kKindConstructor, constructed, "", false}};
}

std::string CallResolver::ownerOf(const Document& doc, const std::string& type, const std::string& name) {
    const std::string owner = doc.environment ? TypeHierarchy(*doc.environment).declaringTypeOf(type, name) : "";
    if (!owner.empty()) return owner;
    return analysis::isArrayTypeName(type) ? type : TypeHierarchy::baseName(type);
}

std::vector<ResolvedTarget> CallResolver::functionCall(const Document& doc, const AstPath& path,
                                                       const nf::FunctionCallNode& call,
                                                       analysis::ScopeResolver& scopes) const {
    // `Class::method(...)` without type arguments is a FunctionCallNode too.
    const std::string& name = call.getFunctionName();
    if (const std::size_t scope = name.rfind("::"); scope != std::string::npos) {
        const std::string method = name.substr(scope + 2);
        return {{kKindMethod, ownerOf(doc, name.substr(0, scope), method), method, true}};
    }
    // MYT-718 — a method of the class around the call wins over a function.
    if (const TypeNode cls = enclosingType(path)) {
        if (doc.environment) {
            const ReceiverTypeResolver resolver(doc.environment, &doc.ast, 0, 0, &scopes.at(path));
            for (const auto& hit : resolver.bareMethodHits(name)) {
                if (hit.params.size() == call.getArgumentCount()) return {{kKindMethod, hit.owner, name, hit.isStatic}};
            }
        }
        auto inherited = nearestMethod(cls.name(), name, [&](const std::string& owner, const MethodDecl& method) {
            return method.parameterCount == call.getArgumentCount()
                && (owner == cls.name() || method.access != ::ast::AccessModifier::PRIVATE);
        });
        if (!inherited.empty()) return inherited;
    }
    return {{kKindFunction, "", name, false}};
}

std::vector<ResolvedTarget> CallResolver::superCall(const Document& doc, const AstPath& path,
                                                    const nc::SuperMethodCallNode& call) const {
    const auto* cls = enclosingType(path).cls;
    if (!cls || !cls->hasParentClass()) return {};
    const std::string& name = call.getMethodName();
    if (doc.environment) {
        const TypeHierarchy hierarchy(*doc.environment);
        const auto hits = hierarchy.methodsNamed(hierarchy.superTypeOf(cls->getClassName()), name,
                                                 analysis::MemberScope::Instance);
        if (!hits.empty()) return {{kKindMethod, hits.front().owner, name, false, true}};
    }
    auto inherited = nearestMethod(TypeHierarchy::baseName(cls->getParentClassName()), name,
        [](const std::string&, const MethodDecl&) { return true; });
    for (auto& target : inherited) target.isExact = true;
    return inherited;
}

std::vector<ResolvedTarget> CallResolver::instanceCall(const Document& doc, const AstPath& path,
                                                       const nc::MethodCallNode& call,
                                                       analysis::ScopeResolver& scopes) const {
    const std::string& name = call.getMethodName();
    if (call.getIsStaticCall()) {
        if (auto* cls = dynamic_cast<const ne::VariableNode*>(call.getObject())) {
            return {{kKindMethod, ownerOf(doc, cls->getName(), name), name, true}};
        }
    }
    if (doc.environment) {
        const ReceiverTypeResolver resolver(doc.environment, &doc.ast, 0, 0, &scopes.at(path));
        // Its full spelling: a call on a `Foo[]` is none of a method of Foo.
        const std::string type = resolver.resolveTypeName(call.getObject(), name);
        if (!type.empty()) return {{kKindMethod, ownerOf(doc, type, name), name, false}};
    }
    std::vector<ResolvedTarget> possible;
    if (const auto it = typesByMethod_.find(name); it != typesByMethod_.end()) {
        for (const auto& type : it->second) {
            if (type.node.cls) possible.push_back({kKindMethod, type.node.name(), name, false});
        }
    }
    return possible;
}

std::vector<ResolvedTarget> CallResolver::nearestMethod(const std::string& start, const std::string& name,
                                                        const MethodTest& fits) const {
    std::unordered_set<std::string> visited;
    std::string current = start;
    while (visited.insert(current).second) {
        const TypeNode type = findType(current).node;
        if (!type.cls) break;
        for (const auto& method : type.methods(&name)) {
            if (fits(current, method)) return {{kKindMethod, current, method.name, method.isStatic}};
        }
        current = TypeHierarchy::baseName(type.cls->getParentClassName());
    }
    return {};
}

std::vector<std::string> CallResolver::overridesOf(const std::string& owner, const std::string& method) const {
    std::vector<std::string> below;
    const auto it = typesByMethod_.find(method);
    if (it == typesByMethod_.end()) return below;
    for (const auto& type : it->second) {
        if (type.node.name() != owner && isBelow(type, owner)) below.push_back(type.node.name());
    }
    return below;
}

bool CallResolver::isBelow(const std::string& type, const std::string& ancestor) const {
    const DeclaredType declared = findType(type);
    return declared.node && type != ancestor && isBelow(declared, ancestor);
}

bool CallResolver::isBelow(const DeclaredType& type, const std::string& ancestor) const {
    const Document* doc = documents_.getDocument(type.uri);
    std::unordered_set<std::string> visited{type.node.name()};
    std::vector<std::string> ahead{type.node.name()};
    while (!ahead.empty()) {
        const std::string current = std::move(ahead.back());
        ahead.pop_back();
        for (auto& parent : supertypesOf(current, doc)) {
            if (parent == ancestor) return true;
            if (visited.insert(parent).second) ahead.push_back(std::move(parent));
        }
    }
    return false;
}

// The document's own imports know best. A type that they do not bring is
// looked up by its name: in the other documents, then in the workspace.
std::vector<std::string> CallResolver::supertypesOf(const std::string& type, const Document* seenFrom) const {
    std::vector<std::string> names;
    if (seenFrom && seenFrom->environment) {
        const TypeHierarchy hierarchy(*seenFrom->environment);
        const auto cls = hierarchy.findClass(type);
        const auto iface = cls ? nullptr : hierarchy.findInterface(type);
        if (cls && cls->hasParentClass()) names.push_back(cls->getParentClassName());
        if (cls) names.insert(names.end(), cls->getImplementedInterfaces().begin(), cls->getImplementedInterfaces().end());
        if (iface) names = iface->getExtendedInterfaces();
        for (auto& name : names) name = TypeHierarchy::baseName(name);
        if (cls || iface) return names;
    }
    if (const TypeNode declared = findType(type).node) {
        for (const auto& name : declared.supertypes()) names.push_back(TypeHierarchy::baseName(name));
        return names;
    }
    if (!graph_) return names;
    for (const auto& known : graph_->findTypes(type)) {
        for (const auto& edge : known.supertypes) names.push_back(edge.name);
    }
    return names;
}

} // namespace mtype::lsp::callhier
