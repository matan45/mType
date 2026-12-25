#include "ValuePath.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"

namespace vm::compiler::analysis
{
    ValuePath ValuePath::of(ast::ASTNode* object)
    {
        ValuePath path;
        while (auto* member = dynamic_cast<ast::nodes::classes::MemberAccessNode*>(object))
        {
            path.fields.insert(path.fields.begin(), member->getMemberName());
            object = member->getObject();
        }
        if (auto* variable = dynamic_cast<ast::nodes::expressions::VariableNode*>(object))
        {
            path.root = variable->getName();
        }
        return path;
    }
}
