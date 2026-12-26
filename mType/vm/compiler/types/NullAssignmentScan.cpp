#include "NullAssignmentScan.hpp"
#include "NullFactKey.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/utils/AstChildren.hpp"
#include "../../../ast/utils/Reachability.hpp"

namespace vm::compiler::types
{
    std::vector<std::string> NullAssignmentScan::keysAssignedIn(std::initializer_list<ast::ASTNode*> parts)
    {
        std::vector<std::string> keys;
        for (auto* part : parts)
        {
            collect(part, keys);
        }
        return keys;
    }

    void NullAssignmentScan::collect(ast::ASTNode* node, std::vector<std::string>& keys)
    {
        if (!node || dynamic_cast<ast::nodes::expressions::LambdaNode*>(node))
        {
            return;
        }
        if (auto key = NullFactKey::ofAssigned(node))
        {
            keys.push_back(std::move(*key));
        }
        // What stands behind a jump never runs and assigns nothing.
        const bool inSequence = ast::utils::statementsOf(node) != nullptr;
        bool runs = true;
        ast::utils::AstChildren::forEach(node, [&](ast::ASTNode* child) {
            if (runs)
            {
                collect(child, keys);
            }
            runs = runs && !(inSequence && ast::utils::isJump(child));
        });
    }
}
