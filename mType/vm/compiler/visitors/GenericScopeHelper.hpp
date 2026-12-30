#pragma once
// MYT-228: shared compile-side utilities for detecting whether a type name
// is a generic parameter declared by some enclosing scope (class / method /
// free function). Used by:
//   - emitInstanceOf / emitCast — to decide whether a type like `T` or
//     `Box<T>` should emit *_TYPEPARAM (resolved at runtime) versus a plain
//     class-name lookup.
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
#include <unordered_set>
#include <vector>
#include "CompilerContext.hpp"
#include "../types/TypeParameterNullability.hpp"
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

    // The names of `declared`, a callee's type parameters, that `bindings` leaves
    // open: only those stand for a type that is not known at the call. A bound one
    // is gone from the types of the call, so a name that is left there is one of
    // the code being compiled, also when both are called `T`.
    std::unordered_set<std::string> openTypeParameters(std::unordered_set<std::string> declared,
                                                       const std::unordered_map<std::string, std::string>& bindings);

    // The type parameters of a method and, unless it is static, of the class
    // `declaringClass` that declares it.
    std::unordered_set<std::string> calleeTypeParameters(const CompilerContext& ctx,
                                                         const std::vector<std::string>& ownTypeParameters,
                                                         bool isStatic, const std::string& declaringClass);

    // What a call that binds `bindings` of `calleeTypeParameters` expects of an
    // argument for a parameter declared `declaredType`.
    types::ExpectedParameter expectedParameter(const std::string& declaredType,
                                               const std::unordered_set<std::string>& calleeTypeParameters,
                                               const std::unordered_map<std::string, std::string>& bindings);

    // The function, method or class being compiled that declares the type
    // parameter `name`; "" when none does.
    std::string typeParamOwnerInScope(const CompilerContext& ctx, const std::string& name);

    using types::typeParamNullability;

    // MYT-280: whether `name` is a type parameter of the function, method or class
    // being compiled that may be instantiated nullable (unbound, or with a
    // nullable constraint). False for a bound parameter and for any other
    // name. A slot of such a type may hold null (MYT-280).
    bool typeParamInScopeMayBeNullable(const CompilerContext& ctx, const std::string& name);

    // MYT-620: the declared bounds (`T extends Iterable<Int>`) of the type
    // parameter `name` of the function, method or class being compiled,
    // innermost scope first. Empty when `name` is not a type parameter in
    // scope, or has no bound.
    std::vector<std::string> typeParamConstraintsInScope(const CompilerContext& ctx, const std::string& name);

    // The bounds of a type parameter that are classes or interfaces: a bound
    // that is a type parameter itself (`U extends T`) is replaced by its own.
    std::vector<std::string> typeParamBoundsInScope(const CompilerContext& ctx, const std::string& name);

    // The type parameters of the class, method and function being compiled, with
    // their bounds. An inner one hides an outer one of the same name.
    std::unordered_map<std::string, std::vector<std::string>> typeParametersInScope(const CompilerContext& ctx);

    // MYT-603: true if any identifier of `typeText` ("T", "T[]", "Bx<T>",
    // "Pair<T, Tag>") is a type parameter in scope.
    bool mentionsTypeParamInScope(const CompilerContext& ctx, const std::string& typeText);

    // MYT-752: `typeText` as it is written to the bytecode, with every type
    // parameter in scope marked: "Box<#T>" (see TYPE_PARAMETER_MARK).
    std::string markTypeParameters(const CompilerContext& ctx, const std::string& typeText);

    // Whether every name in `typeText` means something in the code being
    // compiled: a class, an interface, a built-in type or a type parameter in
    // scope. The type parameters of a callee do not.
    bool namesKnownTypes(const CompilerContext& ctx, const std::string& typeText);

    // Refuses a primitive among the type arguments a program writes.
    void requireObjectTypeArguments(const std::vector<std::string>& typeArguments, const ast::SourceLocation& location);

    // Emits the test `value isClassOf typeText` for the value on the stack.
    // A type that mentions a type parameter in scope ("T", "Pair<T>", "T[]")
    // is read through the parameter's binding at run time.
    void emitInstanceOf(CompilerContext& ctx, const std::string& typeText, ast::ASTNode* node);

    // MYT-741: emits the cast `(typeText) value` by the same rule.
    void emitCast(CompilerContext& ctx, const std::string& typeText, ast::ASTNode* node);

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
