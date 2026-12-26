#include "NullFlowMemo.hpp"
#include "../../../ast/nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../ast/utils/AstChildren.hpp"

namespace vm::compiler::types
{
    bool NullFlowMemo::stores(ast::ASTNode* node)
    {
        if (!node || dynamic_cast<ast::nodes::expressions::LambdaNode*>(node))
        {
            return false;
        }
        if (const auto known = storing.find(node); known != storing.end())
        {
            return known->second;
        }
        bool found = dynamic_cast<ast::AssignmentNode*>(node) || dynamic_cast<ast::MemberAssignmentNode*>(node) ||
                     dynamic_cast<ast::SuperMemberAssignmentNode*>(node);
        ast::utils::AstChildren::forEach(node, [&](ast::ASTNode* part) { found = found || stores(part); });
        storing.emplace(node, found);
        return found;
    }

    const NullFlowState* NullFlowMemo::after(const ast::ASTNode* node, const NullFlowState& before) const
    {
        if (const auto known = states.find(node); known != states.end())
        {
            for (const auto& [start, end] : known->second)
            {
                if (start == before)
                {
                    return &end;
                }
            }
        }
        return nullptr;
    }

    void NullFlowMemo::keep(const ast::ASTNode* node, NullFlowState before, NullFlowState after)
    {
        states[node].emplace_back(std::move(before), std::move(after));
    }

    void NullFlowMemo::clear()
    {
        storing.clear();
        states.clear();
    }
}
