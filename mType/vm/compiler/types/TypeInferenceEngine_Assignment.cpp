#include "TypeInferenceEngine.hpp"
#include <memory>
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/IndexAssignmentNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"

// An assignment that is read (`y = (a[i] = 5)`) has the type of its target, as
// in Java and C#: the value was converted to that type when it was stored.
// Whether it can be null is up to the value. An assignment had no type at all:
// `string s = (count = 5);` compiled.
namespace vm::compiler::types
{
    std::unique_ptr<ast::ASTNode> TypeInferenceEngine::readOfAssignmentTarget(ast::ASTNode* node) const
    {
        if (const auto* variable = dynamic_cast<const ast::AssignmentNode*>(node))
        {
            return std::make_unique<ast::VariableNode>(variable->getVariableName(), variable->getLocation());
        }
        if (const auto* element = dynamic_cast<const ast::IndexAssignmentNode*>(node))
        {
            return std::make_unique<ast::IndexAccessNode>(element->getObjectShared(), element->getIndexShared(),
                                                          element->getLocation());
        }
        if (const auto* member = dynamic_cast<const ast::MemberAssignmentNode*>(node))
        {
            return std::make_unique<ast::MemberAccessNode>(member->getObjectShared(), member->getMemberName(),
                                                           /*isStatic*/ false, member->getLocation(),
                                                           member->getIsSafe());
        }
        return nullptr;
    }

    bool TypeInferenceEngine::inferAssignmentNullable(ast::ASTNode* node) const
    {
        if (const auto* variable = dynamic_cast<const ast::AssignmentNode*>(node))
        {
            return inferExpressionNullable(variable->getValue());
        }
        if (const auto* element = dynamic_cast<const ast::IndexAssignmentNode*>(node))
        {
            return inferExpressionNullable(element->getValue());
        }
        const auto* member = dynamic_cast<const ast::MemberAssignmentNode*>(node);
        // `a?.f = v` stores nothing and gives null when a is null.
        return member && ((member->getIsSafe() && inferExpressionNullable(member->getObject())) ||
                          inferExpressionNullable(member->getValue()));
    }
}
