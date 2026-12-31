#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "MemberHits.hpp"
#include "../../../mType/types/UnifiedType.hpp"

namespace ast { class ASTNode; }
namespace ast::nodes::expressions {
    class VariableNode;
    class IndexAccessNode;
    class TernaryExpNode;
    class CastExpression;
}
namespace ast::nodes::classes {
    class ClassNode;
    class MemberAccessNode;
    class MethodCallNode;
    class NewNode;
    class SuperMemberAccessNode;
    class SuperMethodCallNode;
}
namespace ast::nodes::functions { class FunctionCallNode; }
namespace environment { class Environment; }
namespace environment::registry::builtin { struct BuiltinSignature; }
namespace mtype::lsp::analysis { struct CompletionScope; }
namespace vm::compiler::types { class TypeValidator; }

// Namespace stays `mtype::lsp` (not `mtype::lsp::analysis`) so the engine-side
// `::analysis::*` references elsewhere in the LSP code don't get shadowed.
namespace mtype::lsp {

// MYT-359 — AST-driven receiver-type inference for LSP go-to-definition and
// hover. Replaces the regex-based DocumentManager::inferVariableType(), which
// only saw `Type name = ...` / `Type name = new Type(...)` / `for (Type name :
// ...)` and silently no-op'd on `obj.field.method()`, `getFoo().method()`,
// `arr[0].method()`, `Class::field.field.method()`, `(cond ? a : b).method()`.
//
// Operates as a pure function over the document AST + Environment:
//   - Pulls field types from FieldDefinition::getUnifiedType()        (MYT-357)
//   - Pulls method return types from MethodDefinition::getUnifiedReturnType()
//   - Pulls free-function return types from FunctionDefinition::getUnifiedReturnType()  (MYT-359, this ticket)
//   - Finds fields and methods through analysis::TypeHierarchy, so inherited,
//     interface and implicit-Object members resolve, with the declaring
//     type's generic params substituted from `extends`/`implements` (MYT-425)
//   - Takes locals and parameters from an optional CompletionScope, the
//     caret's exact scope from a CompletionParse (MYT-427); without one it
//     falls back to walking the document AST for local-variable / parameter
//     declarations by line. Then the enclosing class's own or inherited
//     fields for a bare name read inside a method or constructor body (MYT-497)
//   - Types `super.f`, `super.m()`, `((Foo) x)` and `Cls::m()` receivers, the
//     shapes a CompletionParse hands member completion (MYT-428)
//
// Returns nullptr when the receiver shape isn't handled (caller falls back to
// the existing direct-symbol lookup paths in DocumentManager).
class ReceiverTypeResolver {
public:
    // `scope` (MYT-427, optional, borrowed) replaces the line-based local,
    // parameter, enclosing-class and enclosing-callable lookups when given.
    ReceiverTypeResolver(std::shared_ptr<environment::Environment> env,
                         const std::vector<std::unique_ptr<ast::ASTNode>>* documentAst,
                         int cursorLine = 0,
                         int cursorCol = 0,
                         const analysis::CompletionScope* scope = nullptr);

    types::UnifiedTypePtr resolve(const ast::ASTNode* receiver) const;

    // Convenience: resolve and return only the base class/interface name
    // (e.g., "Foo" for Foo, "Foo" for Foo[], "List" for List<Foo>). Empty
    // string if resolution fails. Used by DocumentManager call sites that
    // currently key into symbolLocations by class name. `member` is the one
    // looked up on it (eraseTypeParameter).
    std::string resolveName(const ast::ASTNode* receiver, const std::string& member = {}) const;

    // MYT-496 — the full resolved spelling ("Box<Int>", "Foo[]", "Bar?"),
    // what analysis::TypeHierarchy needs to bind the receiver's own generic
    // arguments and to tell arrays apart. "" if resolution fails. Never use
    // it as a symbolLocations key — that is resolveName's job.
    std::string resolveTypeName(const ast::ASTNode* receiver, const std::string& member = {}) const;

    // Look up a bare variable / class-name's declared type. Public so the
    // legacy DocumentManager::getVariableType API (called from
    // MemberCompletionProvider, SignatureHelpHandler, ReferencesHandler) can
    // route through the same resolver without spinning up a synthetic AST.
    // Order: `this` / `super`, a class name, `Class::field`, a local or a
    // parameter (the scope's innermost binding when a scope is given), a
    // field of the enclosing class (MYT-497), a global.
    types::UnifiedTypePtr lookupVariableType(const std::string& name) const;

    // MYT-497 — `name` read bare (no `this.`) inside a method or constructor
    // body as a field of the enclosing class, own or inherited, with the
    // `extends` bindings in `typeArgs`. Mirrors the compiler
    // (ExpressionCompiler::compileVariable): instance fields only outside
    // static methods, statics from anywhere, and never a parent's private
    // field (the runtime rejects it). nullopt when a class name, a local or a
    // parameter of that name wins, or the cursor isn't inside a class member.
    std::optional<analysis::FieldHit> bareFieldHit(const std::string& name) const;

    // MYT-718 — whose members a bare name inside a member of a class can mean:
    // the class itself in an instance method or constructor, and the statics
    // of the class and each ancestor. Empty outside a class.
    struct BareMemberSource {
        std::string type;
        bool isStatic = false;
    };
    std::vector<BareMemberSource> bareMemberSources() const;

    // MYT-718 — the methods a bare `name(...)` inside a member of a class can
    // call, as the compiler decides it (UnqualifiedCallTarget): in an instance
    // method the class's own, inherited and Object's methods, from anywhere in
    // the class its own and inherited statics; never a parent's private one.
    // They win over a free function. Empty outside a class.
    std::vector<analysis::MethodHit> bareMethodHits(const std::string& name) const;

    // MYT-740 — the types whose members a value of `type` has. For a type
    // parameter of the enclosing method, function or class those of all its
    // `extends` bounds, in order, else Object (its methods always exist).
    // Follows `T extends U` chains and keeps `?`; any other type, and a name
    // the enclosing declarations don't declare, is the only entry, unchanged.
    std::vector<types::UnifiedTypePtr> memberTypes(const types::UnifiedTypePtr& type) const;
    std::vector<std::string> memberTypeNames(const types::UnifiedTypePtr& type) const;

    // MYT-533 — the one of memberTypes that has `member`, else the first.
    // resolveName / resolveTypeName apply it; resolve() keeps the declared
    // `T` for display.
    types::UnifiedTypePtr eraseTypeParameter(const types::UnifiedTypePtr& type, const std::string& member = {}) const;

    // The compiler's rules for which type fits another one, with the type
    // parameters of the enclosing declarations. Needs an environment.
    vm::compiler::types::TypeValidator typeValidator() const;

private:
    types::UnifiedTypePtr resolveVariable(const ast::nodes::expressions::VariableNode& node) const;
    types::UnifiedTypePtr resolveMemberAccess(const ast::nodes::classes::MemberAccessNode& node) const;
    types::UnifiedTypePtr resolveMethodCall(const ast::nodes::classes::MethodCallNode& node) const;
    types::UnifiedTypePtr resolveFunctionCall(const ast::nodes::functions::FunctionCallNode& node) const;
    types::UnifiedTypePtr resolveBuiltinCall(const environment::registry::builtin::BuiltinSignature& builtin,
                                             const ast::nodes::functions::FunctionCallNode& node) const;
    // The T of the Promise<T> that `promise` is: what `await` and blockOn() give.
    types::UnifiedTypePtr resolvePromised(const ast::ASTNode* promise) const;
    types::UnifiedTypePtr resolveIndexAccess(const ast::nodes::expressions::IndexAccessNode& node) const;
    types::UnifiedTypePtr resolveTernary(const ast::nodes::expressions::TernaryExpNode& node) const;
    types::UnifiedTypePtr resolveNew(const ast::nodes::classes::NewNode& node) const;
    // MYT-428 — `super.f`, `super.m()` and `((Foo) x)`. The call resolvers
    // live in ReceiverTypeResolver_Calls.cpp.
    types::UnifiedTypePtr resolveSuperMemberAccess(const ast::nodes::classes::SuperMemberAccessNode& node) const;
    types::UnifiedTypePtr resolveSuperMethodCall(const ast::nodes::classes::SuperMethodCallNode& node) const;
    types::UnifiedTypePtr resolveCast(const ast::nodes::expressions::CastExpression& node) const;
    // The enclosing class's `extends` clause as a receiver spelling
    // ("Box<Int>"), "Object" without one, "" outside a class.
    std::string superTypeName() const;

    // Internal helpers for lookupVariableType's fallback chain.
    types::UnifiedTypePtr findLocalDeclType(const std::string& name) const;
    types::UnifiedTypePtr findParamType(const std::string& name) const;
    // bareFieldHit without the shadowing checks (lookupVariableType has
    // already tried classes, locals and parameters by then).
    std::optional<analysis::FieldHit> enclosingFieldHit(const std::string& name) const;
    // The scope's class when a scope is given, else the line-based finder.
    const ast::nodes::classes::ClassNode* enclosingClassNode() const;
    // The name of the class the code stands in, "" outside of one.
    std::string enclosingClassName() const;

    // The class and callable enclosing the cursor: the scope's exactly when a
    // scope is given (either may be null), else the line-based finders, the
    // class only while the cursor is inside its extent. Found once per
    // resolver (an AST walk each without a scope).
    struct EnclosingMembers {
        const ast::nodes::classes::ClassNode* cls = nullptr;
        const ast::ASTNode* callable = nullptr;
    };
    const EnclosingMembers& enclosingMembers() const;
    // Its callable where the type parameters are in scope; null in script code
    // below a class, where the line-based finder still gives its last method.
    const ast::ASTNode* enclosingCallable() const;

    std::shared_ptr<environment::Environment> env_;
    const std::vector<std::unique_ptr<ast::ASTNode>>* documentAst_;
    int cursorLine_;
    int cursorCol_;
    const analysis::CompletionScope* scope_;
    mutable std::optional<EnclosingMembers> enclosingMembers_;
};

}  // namespace mtype::lsp
