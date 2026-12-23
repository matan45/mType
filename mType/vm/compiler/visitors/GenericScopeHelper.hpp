#pragma once
// MYT-228: shared compile-side utilities for detecting whether a type name
// is a generic parameter declared by some enclosing scope (class / method /
// free function). Used by:
//   - emitInstanceOf / ExpressionCompiler::compileCast — to decide
//     whether a bare RHS like `T` should emit *_TYPEPARAM (resolved at
//     runtime) versus a plain class-name lookup.
//   - FunctionCallHelper / ClassCompiler — to tag a BIND_TYPE_ARGS value
//     as forward-from-caller (kind=1) when the value name itself is a
//     type-param in scope at the call site.
//
// The previous implementations duplicated the same three-way scope walk
// in three different places. Centralising it here keeps the decision
// rule consistent if the scope-tracking design ever changes (e.g. nested
// generic functions, super-method generic forwarding, etc.).

#include <string>
#include <unordered_map>
#include <vector>
#include "CompilerContext.hpp"
#include "../../../ast/GenericTypeParameter.hpp"

namespace ast { class ASTNode; }

namespace vm::compiler::visitors
{
    // Returns true if `name` matches a declared type parameter in any
    // enclosing scope visible at the current compile point. Walks:
    //   1. ctx.currentClassNode->getGenericParameters()
    //   2. ctx.currentMethodNode->getGenericTypeParameters()
    //   3. ctx.currentFunctionNode->getGenericTypeParameters()
    //
    // NOTE: MethodCompilerHelper does NOT push a self-mapping onto
    // ctx.genericTypeBindingStack (only FunctionCompiler does, for free
    // generic functions), so callers that need to detect method-level T
    // MUST consult this helper rather than the binding stack alone.
    bool isTypeParamInScope(const CompilerContext& ctx, const std::string& name);

    // MYT-280: whether the type parameter `name` among `params` may be
    // instantiated with a nullable type: 1 when it has no constraint or any
    // nullable one, 0 when every constraint is non-nullable, -1 when `name`
    // is not one of `params`.
    // Whether `name` is a type parameter of the function, method or class
    // being compiled that may be instantiated nullable (unbound, or with a
    // nullable constraint). False for a bound parameter and for any other
    // name. A slot of such a type may hold null (MYT-280).
    bool typeParamInScopeMayBeNullable(const CompilerContext& ctx, const std::string& name);

    int typeParamNullability(const std::vector<ast::GenericTypeParameter>& params,
                             const std::string& name);

    // MYT-620: the declared bounds (`T extends Iterable<Int>`) of the type
    // parameter `name` of the function, method or class being compiled,
    // innermost scope first. Empty when `name` is not a type parameter in
    // scope, or has no bound.
    std::vector<std::string> typeParamConstraintsInScope(const CompilerContext& ctx, const std::string& name);

    // The bounds of a type parameter that are classes or interfaces: a bound
    // that is a type parameter itself (`U extends T`) is replaced by its own.
    std::vector<std::string> typeParamBoundsInScope(const CompilerContext& ctx, const std::string& name);

    // MYT-603: true if any identifier of `typeText` ("T", "T[]", "Bx<T>",
    // "Pair<T, Tag>") is a type parameter in scope.
    bool mentionsTypeParamInScope(const CompilerContext& ctx, const std::string& typeText);

    // Emits the test `value isClassOf typeText` for the value on the stack.
    // A type that mentions a type parameter in scope ("T", "Pair<T>", "T[]")
    // is read through the parameter's binding at run time.
    void emitInstanceOf(CompilerContext& ctx, const std::string& typeText, ast::ASTNode* node);

    // MYT-228 / MYT-603: emits BIND_TYPE_ARGS staging `bindings` for the next
    // CALL_* (nothing when empty). A value that mentions an in-scope type
    // parameter is ForwardFromCaller: the VM substitutes the caller's
    // bindings into it at run time, so `inner<T[]>` binds "Num[]" rather
    // than the literal "T[]". Every other value is Concrete. Shared by free
    // function, static and instance method calls.
    void emitBindTypeArgs(CompilerContext& ctx,
                          ast::ASTNode* node,
                          const std::unordered_map<std::string, std::string>& bindings);
}
