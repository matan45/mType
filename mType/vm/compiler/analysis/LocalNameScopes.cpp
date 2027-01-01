#include "LocalNameScopes.hpp"

#include <algorithm>
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../ast/nodes/statements/CatchNode.hpp"
#include "../../../ast/nodes/statements/ForEachNode.hpp"
#include "../../../ast/nodes/statements/ForNode.hpp"
#include "../../../ast/nodes/statements/SwitchNode.hpp"

namespace vm::compiler::analysis
{
    namespace
    {
        // The compiler's scopes (as LambdaCaptureStability reads them).
        bool opensScope(ast::ASTNode* node)
        {
            return dynamic_cast<ast::BlockNode*>(node) || dynamic_cast<ast::ForNode*>(node) ||
                   dynamic_cast<ast::ForEachNode*>(node) || dynamic_cast<ast::CatchNode*>(node) ||
                   dynamic_cast<ast::SwitchNode*>(node) || dynamic_cast<ast::LambdaNode*>(node);
        }
    }

    LocalNameScopes::LocalNameScopes(const std::vector<std::string>& parameters)
    {
        scopes.emplace_back(parameters.begin(), parameters.end());
    }

    bool LocalNameScopes::declaresLocal(const ast::AssignmentNode& assignment)
    {
        return assignment.getVariableType() != value::ValueType::VOID || assignment.getDeclaresInferredLocal();
    }

    bool LocalNameScopes::isLocal(const std::string& name) const
    {
        return std::any_of(scopes.begin(), scopes.end(), [&](const auto& scope) { return scope.count(name) > 0; });
    }

    void LocalNameScopes::enter(ast::ASTNode* node)
    {
        if (opensScope(node))
        {
            scopes.emplace_back();
        }
        declareOnEntry(node);
    }

    void LocalNameScopes::leave(ast::ASTNode* node)
    {
        // A declaration binds its name after its value is evaluated.
        auto* assignment = dynamic_cast<ast::AssignmentNode*>(node);
        if (assignment && declaresLocal(*assignment))
        {
            scopes.back().insert(assignment->getVariableName());
        }
        if (opensScope(node))
        {
            scopes.pop_back();
        }
    }

    // Names bound when the node's body starts.
    void LocalNameScopes::declareOnEntry(ast::ASTNode* node)
    {
        if (auto* lambda = dynamic_cast<ast::LambdaNode*>(node))
        {
            for (const auto& parameter : lambda->getParameters())
            {
                scopes.back().insert(parameter.name);
            }
        }
        else if (auto* forEach = dynamic_cast<ast::ForEachNode*>(node))
        {
            scopes.back().insert(forEach->getVariableName());
        }
        else if (auto* catchNode = dynamic_cast<ast::CatchNode*>(node))
        {
            scopes.back().insert(catchNode->getVariableName());
        }
    }
}
