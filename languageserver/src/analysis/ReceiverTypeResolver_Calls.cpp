// MYT-428 — call receivers for ReceiverTypeResolver: `obj.m()`, `f()`,
// `Cls::m()` and `super.m()`. Split out of ReceiverTypeResolver.cpp, which
// keeps variables, fields, indexing, `new` and casts; all four call shapes
// share one "methods named m on T, choose the overload, substitute" lookup here.

#include "ReceiverTypeResolver.hpp"

#include "OverloadChoice.hpp"
#include "TypeHierarchy.hpp"
#include "TypeNames.hpp"

#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionCallNode.hpp"

#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/FunctionDefinition.hpp"
#include "../../../mType/environment/registry/builtin/BuiltinSignatures.hpp"
#include "../../../mType/types/BuiltinPromise.hpp"

namespace mtype::lsp {

namespace {

// MYT-425 — own, inherited, implicit-Object and (for interface receivers,
// MYT-362) extended-interface methods named `method` on `ownerType`, with the
// return type substituted from the owner's generic bindings. Falls back to
// the other scope to mirror DocumentManager's handling of upper-case
// receivers whose method is actually instance-side (or vice versa). When no
// method has as many parameters, the first (most-derived) one answers.
// A call's type arguments count when they are written; inferring them is out
// of scope (MYT-359).
types::UnifiedTypePtr methodReturnType(const environment::Environment& env,
                                       const std::string& ownerType,
                                       const std::string& method,
                                       analysis::MemberScope primary,
                                       const analysis::OverloadChoice& overloads,
                                       const analysis::OverloadChoice::Call& call) {
    if (ownerType.empty()) return nullptr;
    const analysis::TypeHierarchy hierarchy(env);
    const auto secondary = primary == analysis::MemberScope::Static ? analysis::MemberScope::Instance
                                                                     : analysis::MemberScope::Static;
    auto hits = hierarchy.methodsNamed(ownerType, method, primary);
    if (hits.empty()) hits = hierarchy.methodsNamed(ownerType, method, secondary);
    if (hits.empty()) return nullptr;

    const auto* fitting = overloads.method(hits, call);
    const auto& chosen = fitting ? *fitting : hits.front();
    return analysis::callResult(chosen, call.typeArguments);
}

types::UnifiedTypePtr functionResult(const runtimeTypes::global::FunctionDefinition& func,
                                     const std::vector<std::string>& typeArguments) {
    return analysis::substituteTypeArgs(
        func.getUnifiedReturnType(),
        analysis::bindTypeArguments(analysis::typeParameterNames(func.getGenericTypeParameters()), typeArguments));
}

}  // namespace

types::UnifiedTypePtr ReceiverTypeResolver::resolveMethodCall(
    const ast::nodes::classes::MethodCallNode& node) const {
    if (!env_) return nullptr;
    const auto scope = node.getIsStaticCall() ? analysis::MemberScope::Static
                                              : analysis::MemberScope::Instance;
    return methodReturnType(*env_, resolveTypeName(node.getObject(), node.getMethodName()),
                            node.getMethodName(), scope, analysis::OverloadChoice(*env_, *this),
                            {node.getArguments(), node.getGenericTypeArguments(), enclosingClassName()});
}

// `Cls::m()` parses as a FunctionCallNode named "Cls::m" (ExpressionParser
// parseScopeResolution), so a qualified name is a static method of the class
// left of the last `::` first (MYT-428), then a registered function as before.
types::UnifiedTypePtr ReceiverTypeResolver::resolveFunctionCall(
    const ast::nodes::functions::FunctionCallNode& node) const {
    if (!env_) return nullptr;
    const std::string& name = node.getFunctionName();
    const analysis::OverloadChoice overloads(*env_, *this);
    const analysis::OverloadChoice::Call call{node.getArguments(), node.getGenericTypeArguments(),
                                              enclosingClassName()};
    if (const auto sep = name.rfind("::"); sep != std::string::npos) {
        if (auto t = methodReturnType(*env_, name.substr(0, sep), name.substr(sep + 2),
                                      analysis::MemberScope::Static, overloads, call)) {
            return t;
        }
    }
    // MYT-718 — a bare call of a method of the enclosing class.
    const auto bareHits = bareMethodHits(name);
    if (const auto* hit = overloads.method(bareHits, call)) {
        return analysis::callResult(*hit, call.typeArguments);
    }
    if (auto func = overloads.function(name, call)) return functionResult(*func, call.typeArguments);
    if (auto func = env_->findFunction(name)) return functionResult(*func, call.typeArguments);
    // The compiler types a call to a builtin native from the same table.
    const auto* builtin = environment::registry::builtin::findBuiltinSignature(name);
    return builtin ? resolveBuiltinCall(*builtin, node) : nullptr;
}

// MYT-699 — the `T` of blockOn(Promise<T>) is what the argument's promise holds.
types::UnifiedTypePtr ReceiverTypeResolver::resolveBuiltinCall(
    const environment::registry::builtin::BuiltinSignature& builtin, const ast::nodes::functions::FunctionCallNode& node) const {
    const std::string result(builtin.returnType);
    if (builtin.typeParameters.empty()) return analysis::unifiedTypeFromTypeName(result);
    if (node.hasGenericTypeArguments()) {
        return analysis::substituteTypeArgs(analysis::unifiedTypeFromTypeName(result),
                                            analysis::bindTypeArguments(builtin.typeParameters, node.getGenericTypeArguments()));
    }
    const auto& arguments = node.getArguments();
    return arguments.size() == 1 ? resolvePromised(arguments.front().get()) : nullptr;
}

types::UnifiedTypePtr ReceiverTypeResolver::resolvePromised(const ast::ASTNode* promise) const {
    const auto type = resolve(promise);
    const bool isPromise = type && type->getTypeArguments().size() == 1 &&
                           types::BuiltinPromise::isNamedBy(analysis::typeNameOf(type), nullptr);
    return isPromise ? type->getTypeArguments().front() : nullptr;
}

// MYT-428 — `super.m()` calls the parent's method with the `extends`
// bindings (`super.get()` in `IntBox extends Box<Int>` is an Int).
types::UnifiedTypePtr ReceiverTypeResolver::resolveSuperMethodCall(
    const ast::nodes::classes::SuperMethodCallNode& node) const {
    if (!env_) return nullptr;
    return methodReturnType(*env_, superTypeName(), node.getMethodName(), analysis::MemberScope::Instance,
                            analysis::OverloadChoice(*env_, *this),
                            {node.getArguments(), node.getGenericTypeArguments(), enclosingClassName()});
}

}  // namespace mtype::lsp
