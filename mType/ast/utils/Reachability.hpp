#pragma once

// Which statements can run, as far as the language decides it from their form
// alone. Header-only, as ImportClosure.hpp.

#include "../ASTNode.hpp"
#include "../nodes/expressions/BoolNode.hpp"
#include "../nodes/functions/ReturnNode.hpp"
#include "../nodes/statements/BreakNode.hpp"
#include "../nodes/statements/ContinueNode.hpp"
#include "../nodes/statements/ThrowNode.hpp"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace ast::utils
{
    // A return, throw, break or continue: the statement behind it cannot run.
    inline bool isJump(const std::unique_ptr<ASTNode>& statement)
    {
        auto* node = statement.get();
        return dynamic_cast<nodes::functions::ReturnNode*>(node) || dynamic_cast<nodes::statements::ThrowNode*>(node) ||
               dynamic_cast<nodes::statements::BreakNode*>(node) || dynamic_cast<nodes::statements::ContinueNode*>(node);
    }

    // How many of `statements` can run.
    inline size_t reachableCount(const std::vector<std::unique_ptr<ASTNode>>& statements)
    {
        const auto last = std::find_if(statements.begin(), statements.end(), isJump);
        return last == statements.end() ? statements.size() : static_cast<size_t>(last - statements.begin()) + 1;
    }

    // What a condition always is: the literal `true` or `false`, else nothing.
    inline std::optional<bool> decidedCondition(ASTNode* condition)
    {
        const auto* literal = dynamic_cast<nodes::expressions::BoolNode*>(condition);
        return literal ? std::optional<bool>(literal->getValue()) : std::nullopt;
    }
}
