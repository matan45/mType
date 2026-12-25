#pragma once
#include <optional>
#include <string>
#include <vector>
#include "../../../ast/ASTNode.hpp"

namespace vm::compiler::visitors
{
    // One operand of a chain of `+` that makes a text: an expression, or the
    // text of the literals that stand there.
    struct ConcatSegment
    {
        ast::ASTNode* node;
        std::optional<std::string> text;
    };

    // The operands with neighbouring literals joined: `"a" + 1 + x` has the
    // two operands "a1" and x. Literals are formatted as they are at run time.
    std::vector<ConcatSegment> joinLiterals(const std::vector<ast::ASTNode*>& operands);
}
