#include "SignatureHelpHandler.hpp"

#include "CompletionScopeProvider.hpp"
#include "../analysis/CallSiteScanner.hpp"
#include "../analysis/MemberHits.hpp"
#include "../analysis/ReceiverExpression.hpp"
#include "../analysis/ReceiverTypeResolver.hpp"
#include "../analysis/TypeHierarchy.hpp"
#include "../analysis/TypeNames.hpp"

#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/ConstructorDefinition.hpp"
#include "../../../mType/environment/registry/FunctionDefinition.hpp"
#include "../../../mType/environment/registry/FunctionRegistry.hpp"
#include "../../../mType/environment/registry/builtin/BuiltinSignatures.hpp"

#include <algorithm>

// MYT-429 — where signature help finds each kind of callee. Everything is read
// from the environment at the caret, which already holds what the document's
// imports bring in, so imported functions, classes and their hierarchies are
// covered without a separate lookup.

namespace mtype::lsp {

// The environment the call is resolved in, and the parse and scope the
// receiver is typed against (MYT-427's caret context when it placed the
// caret, else the document's last good parse).
struct SignatureHelpHandler::Resolution {
    std::shared_ptr<const CompletionContext> context;  // keeps parse.roots and scope alive
    std::shared_ptr<const CompletionContext> owner;    // keeps an overlay environment's parse alive
    std::shared_ptr<environment::Environment> env;
    const std::vector<std::unique_ptr<ast::ASTNode>>* roots = nullptr;
    const analysis::CompletionScope* scope = nullptr;
    int line = 0;
    int character = 0;
};

namespace {

std::vector<ParameterInfo> parametersOf(const std::vector<std::pair<std::string, value::ParameterType>>& params) {
    std::vector<ParameterInfo> out;
    out.reserve(params.size());
    for (const auto& [name, type] : params) out.push_back(ParameterInfo{name, type.toString()});
    return out;
}

SignatureInfo fromFunction(const runtimeTypes::global::FunctionDefinition& fn) {
    SignatureInfo sig;
    sig.name = fn.getName();
    sig.label = analysis::functionSignatureLabel(fn);
    sig.parameters = parametersOf(fn.getParameters());
    sig.returnType = analysis::renderValueTypeName(fn.getReturnType(), fn.getReturnClassName());
    return sig;
}

SignatureInfo fromMethod(const analysis::MethodHit& hit) {
    SignatureInfo sig;
    sig.name = hit.name;
    sig.label = analysis::methodSignatureLabel(hit);
    for (const auto& [name, type] : hit.params) sig.parameters.push_back(ParameterInfo{name, type});
    sig.returnType = hit.returnType;
    sig.isStatic = hit.isStatic;
    return sig;
}

SignatureInfo fromConstructor(const std::string& className, const runtimeTypes::klass::ConstructorDefinition& ctor) {
    SignatureInfo sig;
    sig.name = className;
    sig.label = analysis::constructorSignatureLabel(className, ctor);
    sig.parameters = parametersOf(ctor.getParametersWithTypes());
    return sig;
}

// A class without a declared constructor gets the compiler's implicit one.
SignatureInfo implicitConstructor(const std::string& className) {
    SignatureInfo sig;
    sig.name = className;
    sig.label = analysis::SignatureLabelBuilder().append("public ").append(className).append("()").build();
    return sig;
}

SignatureInfo fromBuiltin(const environment::registry::builtin::BuiltinSignature& builtin) {
    SignatureInfo sig;
    sig.name = std::string(builtin.name);
    sig.label = analysis::functionSignatureLabel(builtin.name, builtin.typeParameters, builtin.params, builtin.returnType);
    for (const auto& [type, name] : builtin.params) sig.parameters.push_back(ParameterInfo{name, type});
    sig.returnType = std::string(builtin.returnType);
    return sig;
}

// The methods `name` names on `type`: `first` scope, else the other one (as
// hover does: an instance call can reach a static, `Cls::m` an instance).
std::vector<SignatureInfo> methodsOf(const environment::Environment& env, const std::string& type,
                                     const std::string& name, analysis::MemberScope first) {
    std::vector<SignatureInfo> out;
    if (type.empty()) return out;
    const analysis::TypeHierarchy hierarchy(env);
    const auto other = first == analysis::MemberScope::Static ? analysis::MemberScope::Instance
                                                              : analysis::MemberScope::Static;
    for (const auto scope : {first, other}) {
        for (const auto& hit : hierarchy.methodsNamed(type, name, scope)) out.push_back(fromMethod(hit));
        if (!out.empty()) break;
    }
    return out;
}

} // namespace

std::vector<SignatureInfo> SignatureHelpHandler::collect(const std::string& uri, const Position& position,
                                                         const analysis::CallSite& site) {
    auto* doc = documentManager_->getDocument(uri);
    if (!doc) return {};

    Resolution at;
    at.line = position.line;
    at.character = position.character;
    at.context = scopes_->contextAt(uri, position);
    if (at.context && at.context->environment) {
        at.env = at.context->environment;
        at.roots = &at.context->parse.roots;
        at.scope = &at.context->scope;
    } else {
        auto ref = scopes_->environmentAt(uri, position);
        at.owner = ref.owner;
        at.env = ref.environment ? ref.environment : doc->environment;
        at.roots = doc->ast.empty() ? nullptr : &doc->ast;
    }
    if (!at.env) return {};

    std::vector<SignatureInfo> out;
    switch (site.kind) {
        case analysis::CalleeKind::Function: out = functionSignatures(at, site); break;
        case analysis::CalleeKind::Method:
        case analysis::CalleeKind::StaticMethod: out = methodSignatures(at, site); break;
        default: out = constructorSignatures(at, site); break;
    }
    std::stable_sort(out.begin(), out.end(), [](const SignatureInfo& a, const SignatureInfo& b) {
        return a.parameters.size() < b.parameters.size();
    });
    return out;
}

std::vector<SignatureInfo> SignatureHelpHandler::functionSignatures(const Resolution& at,
                                                                    const analysis::CallSite& site) const {
    std::vector<SignatureInfo> out;
    // Inside a class, `m(x)` names the class's own or an inherited method
    // before a free function (MYT-718), which only another arity reaches.
    const ReceiverTypeResolver resolver(at.env, at.roots, at.line, at.character, at.scope);
    for (const auto& hit : resolver.bareMethodHits(site.name)) out.push_back(fromMethod(hit));
    const auto isTaken = [methods = out](std::size_t arity) {
        return std::any_of(methods.begin(), methods.end(), [arity](const SignatureInfo& method) {
            return method.parameters.size() == arity;
        });
    };
    if (auto functions = at.env->getFunctionRegistry()) {
        for (const auto& fn : functions->getAllFunctionOverloads(site.name)) {
            if (fn && !isTaken(fn->getParameters().size())) out.push_back(fromFunction(*fn));
        }
    }
    if (!out.empty()) return out;
    if (const auto* builtin = environment::registry::builtin::findBuiltinSignature(site.name)) out.push_back(fromBuiltin(*builtin));
    return out;
}

std::vector<SignatureInfo> SignatureHelpHandler::methodSignatures(const Resolution& at,
                                                                  const analysis::CallSite& site) const {
    if (site.kind == analysis::CalleeKind::StaticMethod) {
        return methodsOf(*at.env, site.receiverText, site.name, analysis::MemberScope::Static);
    }
    for (const auto& type : receiverTypes(at, site.receiverText)) {
        auto methods = methodsOf(*at.env, type, site.name, analysis::MemberScope::Instance);
        if (!methods.empty()) return methods;
    }
    return {};
}

std::vector<SignatureInfo> SignatureHelpHandler::constructorSignatures(const Resolution& at,
                                                                       const analysis::CallSite& site) const {
    std::string type = site.name;
    if (site.kind == analysis::CalleeKind::ThisConstructor) type = enclosingType(at, "this");
    if (site.kind == analysis::CalleeKind::SuperConstructor) type = enclosingType(at, "super");
    const std::string className = analysis::TypeHierarchy::baseName(type);
    if (className.empty()) return {};

    const auto cls = analysis::TypeHierarchy(*at.env).findClass(className);
    if (!cls) return {};
    std::vector<SignatureInfo> out;
    for (const auto& ctor : cls->getConstructors()) {
        if (ctor) out.push_back(fromConstructor(className, *ctor));
    }
    if (out.empty()) out.push_back(implicitConstructor(className));
    return out;
}

// The full type spelling of `this` / `super`, "" outside a class. They don't
// parse as expressions on their own.
std::string SignatureHelpHandler::enclosingType(const Resolution& at, const std::string& thisOrSuper) {
    const ReceiverTypeResolver resolver(at.env, at.roots, at.line, at.character, at.scope);
    return analysis::typeNameOf(resolver.lookupVariableType(thisOrSuper));
}

// The full type spellings of a receiver expression ("Box<Int>", "Shape"; each
// bound of a type parameter), empty when it can't be typed.
std::vector<std::string> SignatureHelpHandler::receiverTypes(const Resolution& at,
                                                             const std::string& receiverText) {
    if (receiverText == "this" || receiverText == "super") return {enclosingType(at, receiverText)};
    return analysis::resolveReceiverExpressionTypes(receiverText, at.env, at.roots,
                                                    at.line, at.character, at.scope);
}

} // namespace mtype::lsp
