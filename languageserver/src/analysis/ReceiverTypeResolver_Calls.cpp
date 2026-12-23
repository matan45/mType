// MYT-428 — call receivers for ReceiverTypeResolver: `obj.m()`, `f()`,
// `Cls::m()` and `super.m()`. Split out of ReceiverTypeResolver.cpp, which
// keeps variables, fields, indexing, `new` and casts; all four call shapes
// share one "methods named m on T, pick by arity, substitute" lookup here.

#include "ReceiverTypeResolver.hpp"

#include "TypeHierarchy.hpp"
#include "TypeNames.hpp"

#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionCallNode.hpp"

#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/FunctionDefinition.hpp"
#include "../../../mType/environment/registry/builtin/BuiltinSignatures.hpp"

namespace mtype::lsp {

namespace {

// Coarse overload disambiguation: the first (most-derived) hit whose arity
// matches the call, else the first hit. Generic-arg inference is out of
// scope (MYT-359).
const analysis::MethodHit& pickByArity(const std::vector<analysis::MethodHit>& hits,
                                       size_t argCount) {
    for (const auto& hit : hits) {
        if (hit.params.size() == argCount) return hit;
    }
    return hits.front();
}

// MYT-425 — own, inherited, implicit-Object and (for interface receivers,
// MYT-362) extended-interface methods named `method` on `ownerType`, with the
// return type substituted from the owner's generic bindings. Falls back to
// the other scope to mirror DocumentManager's handling of upper-case
// receivers whose method is actually instance-side (or vice versa).
types::UnifiedTypePtr methodReturnType(const environment::Environment& env,
                                       const std::string& ownerType,
                                       const std::string& method,
                                       analysis::MemberScope primary,
                                       size_t argCount) {
    if (ownerType.empty()) return nullptr;
    const analysis::TypeHierarchy hierarchy(env);
    const auto secondary = primary == analysis::MemberScope::Static ? analysis::MemberScope::Instance
                                                                     : analysis::MemberScope::Static;
    auto hits = hierarchy.methodsNamed(ownerType, method, primary);
    if (hits.empty()) hits = hierarchy.methodsNamed(ownerType, method, secondary);
    if (hits.empty()) return nullptr;

    const auto& chosen = pickByArity(hits, argCount);
    return analysis::substituteTypeArgs(chosen.declaredReturn, chosen.typeArgs);
}

// A bare `m(x)` inside a class names the class's own method of that arity
// before a free function or a builtin, as in the compiler
// (UnqualifiedCallTarget); null when it declares none.
types::UnifiedTypePtr ownMethodReturnType(const environment::Environment& env,
                                          const std::string& enclosingType,
                                          const std::string& method,
                                          size_t argCount) {
    if (enclosingType.empty()) return nullptr;
    const analysis::TypeHierarchy hierarchy(env);
    for (const auto scope : {analysis::MemberScope::Instance, analysis::MemberScope::Static}) {
        for (const auto& hit : hierarchy.methodsNamed(enclosingType, method, scope)) {
            if (hit.depth == 0 && hit.params.size() == argCount) {
                return analysis::substituteTypeArgs(hit.declaredReturn, hit.typeArgs);
            }
        }
    }
    return nullptr;
}

}  // namespace

types::UnifiedTypePtr ReceiverTypeResolver::resolveMethodCall(
    const ast::nodes::classes::MethodCallNode& node) const {
    if (!env_) return nullptr;
    const auto scope = node.getIsStaticCall() ? analysis::MemberScope::Static
                                              : analysis::MemberScope::Instance;
    return methodReturnType(*env_, resolveTypeName(node.getObject()), node.getMethodName(),
                            scope, node.getArguments().size());
}

// `Cls::m()` parses as a FunctionCallNode named "Cls::m" (ExpressionParser
// parseScopeResolution), so a qualified name is a static method of the class
// left of the last `::` first (MYT-428), then a registered function as before.
types::UnifiedTypePtr ReceiverTypeResolver::resolveFunctionCall(
    const ast::nodes::functions::FunctionCallNode& node) const {
    if (!env_) return nullptr;
    const std::string& name = node.getFunctionName();
    if (const auto sep = name.rfind("::"); sep != std::string::npos) {
        if (auto t = methodReturnType(*env_, name.substr(0, sep), name.substr(sep + 2),
                                      analysis::MemberScope::Static, node.getArguments().size())) {
            return t;
        }
    }
    const auto* enclosing = enclosingMembers().cls;
    if (auto own = ownMethodReturnType(*env_, enclosing ? enclosing->getClassName() : "", name,
                                       node.getArguments().size())) {
        return own;
    }
    if (auto func = env_->findFunction(name)) return func->getUnifiedReturnType();
    // The compiler types a call to a builtin native from the same table.
    const auto* builtin = environment::registry::builtin::findBuiltinSignature(name);
    return builtin ? analysis::unifiedTypeFromTypeName(std::string(builtin->returnType)) : nullptr;
}

// MYT-428 — `super.m()` calls the parent's method with the `extends`
// bindings (`super.get()` in `IntBox extends Box<Int>` is an Int).
types::UnifiedTypePtr ReceiverTypeResolver::resolveSuperMethodCall(
    const ast::nodes::classes::SuperMethodCallNode& node) const {
    if (!env_) return nullptr;
    return methodReturnType(*env_, superTypeName(), node.getMethodName(),
                            analysis::MemberScope::Instance, node.getArguments().size());
}

}  // namespace mtype::lsp
