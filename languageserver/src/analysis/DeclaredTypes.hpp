#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../../mType/types/UnifiedType.hpp"

namespace ast { class ASTNode; }
namespace ast::nodes::classes { class ClassNode; }
namespace ast::nodes::statements {
    class AssignmentNode;
    class ForEachNode;
}
namespace vm::compiler::types { class TypeValidator; }

namespace mtype::lsp::analysis
{
    // MYT-427 — the declared types of the AST's binding constructs, in the
    // shapes ReceiverTypeResolver has always used (primitives through
    // UnifiedType::primitive, everything else through TypeNames). One home so
    // the receiver resolver and the ScopeResolver agree on every binding.

    // `int n`, `Foo f`, `List<Int> l`, `Foo[] a`. Null for an untyped (VOID)
    // assignment — `x = 5;` declares nothing by itself. Nullability is not
    // part of the type (AssignmentNode::isNullableType carries it).
    ::types::UnifiedTypePtr declaredTypeOf(const ast::nodes::statements::AssignmentNode& node);

    // The loop variable of `for (Foo f : xs)`.
    ::types::UnifiedTypePtr declaredTypeOf(const ast::nodes::statements::ForEachNode& node);

    // The parameters of a FunctionNode, MethodNode or ConstructorNode, in
    // declaration order, with their full declared spelling ("Box<Apple>",
    // "Foo[]"). Empty for any other node.
    std::vector<std::pair<std::string, ::types::UnifiedTypePtr>> callableParameters(const ast::ASTNode& callable);

    // MYT-533 — what a receiver typed by the type parameter `name` erases to
    // where `callable` (a FunctionNode or MethodNode; may be null) and `cls`
    // (may be null) are in scope. The callable's own type parameters shadow
    // the class's. The spellings of its `extends` bounds ("Fruit",
    // "Comparable<T>"; MYT-740: several for `<T extends A, T extends B>`),
    // none for an unbounded one, nullopt when neither declares `name`.
    // Reads the declared parameters only, never the shape of a type.
    std::optional<std::vector<std::string>> typeParameterBounds(const std::string& name,
                                                                const ast::ASTNode* callable,
                                                                const ast::nodes::classes::ClassNode* cls);

    // Tells `validator` the type parameters of `callable` and `cls`, which it
    // borrows.
    void useTypeParameters(vm::compiler::types::TypeValidator& validator, const ast::ASTNode* callable,
                           const ast::nodes::classes::ClassNode* cls);

    // int / float / string / bool for an integer, float, string or bool
    // literal; null for anything else.
    ::types::UnifiedTypePtr literalTypeOf(const ast::ASTNode* node);
}
