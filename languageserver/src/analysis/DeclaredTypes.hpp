#pragma once

#include <string>
#include <utility>
#include <vector>

#include "../../../mType/types/UnifiedType.hpp"

namespace ast { class ASTNode; }
namespace ast::nodes::statements {
    class AssignmentNode;
    class ForEachNode;
}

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

    // int / float / string / bool for an integer, float, string or bool
    // literal; null for anything else.
    ::types::UnifiedTypePtr literalTypeOf(const ast::ASTNode* node);
}
