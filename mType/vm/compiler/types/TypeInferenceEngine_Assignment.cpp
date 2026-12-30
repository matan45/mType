#include "TypeInferenceEngine.hpp"
#include "NullFlowPreview.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/IndexAssignmentNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../ast/utils/AstChildren.hpp"

// An assignment that is read (`y = (a[i] = 5)`) has the type of its target, as
// in Java and C#: the value was converted to that type when it was stored.
// Whether it can be null is up to the value. An assignment had no type at all:
// `string s = (count = 5);` compiled.
//
// The target is inferred through a node that reads it and lives for the call
// only. inferExpressionType and inferExpressionClassName keep their results by
// the node's address, except a variable's, so an element and a field do not go
// through them: a later node at the same address would get this one's type.
namespace vm::compiler::types
{
    namespace
    {
        ast::IndexAccessNode readOf(const ast::IndexAssignmentNode& element)
        {
            return ast::IndexAccessNode(element.getObjectShared(), element.getIndexShared(), element.getLocation());
        }

        ast::MemberAccessNode readOf(const ast::MemberAssignmentNode& member)
        {
            return ast::MemberAccessNode(member.getObjectShared(), member.getMemberName(), /*isStatic*/ false,
                                         member.getLocation(), member.getIsSafe());
        }
    }

    value::ValueType TypeInferenceEngine::inferAssignmentType(ast::ASTNode* node) const
    {
        if (const auto* variable = dynamic_cast<const ast::AssignmentNode*>(node))
        {
            ast::VariableNode read(variable->getVariableName(), variable->getLocation());
            return inferExpressionType(&read);
        }
        if (const auto* element = dynamic_cast<const ast::IndexAssignmentNode*>(node))
        {
            ast::IndexAccessNode read = readOf(*element);
            return inferIndexAccessType(&read);
        }
        if (const auto* member = dynamic_cast<const ast::MemberAssignmentNode*>(node))
        {
            ast::MemberAccessNode read = readOf(*member);
            return inferMemberAccessType(&read);
        }
        if (const auto* superField = dynamic_cast<const ast::SuperMemberAssignmentNode*>(node))
        {
            return inferSuperFieldType(superField->getMemberName());
        }
        return value::ValueType::VOID;
    }

    std::string TypeInferenceEngine::inferAssignmentClassName(ast::ASTNode* node) const
    {
        if (const auto* variable = dynamic_cast<const ast::AssignmentNode*>(node))
        {
            ast::VariableNode read(variable->getVariableName(), variable->getLocation());
            return inferExpressionClassName(&read);
        }
        if (const auto* element = dynamic_cast<const ast::IndexAssignmentNode*>(node))
        {
            ast::IndexAccessNode read = readOf(*element);
            return inferIndexAccessClassName(&read);
        }
        if (const auto* member = dynamic_cast<const ast::MemberAssignmentNode*>(node))
        {
            ast::MemberAccessNode read = readOf(*member);
            return inferMemberAccessClassName(&read);
        }
        if (const auto* superField = dynamic_cast<const ast::SuperMemberAssignmentNode*>(node))
        {
            return inferSuperFieldClassName(superField->getMemberName());
        }
        return "";
    }

    bool TypeInferenceEngine::inferAssignmentNullable(ast::ASTNode* node) const
    {
        const auto* member = dynamic_cast<const ast::MemberAssignmentNode*>(node);
        // `a?.f = v` stores nothing and gives null when a is null.
        if (member && member->getIsSafe() && inferExpressionNullable(member->getObject()))
        {
            return true;
        }
        auto* value = storedValue(node);
        return value && askStoredValue(node, value, &TypeInferenceEngine::inferExpressionNullable);
    }

    ast::ASTNode* TypeInferenceEngine::storedValue(ast::ASTNode* node)
    {
        if (const auto* variable = dynamic_cast<const ast::AssignmentNode*>(node))
        {
            return variable->getValue();
        }
        if (const auto* element = dynamic_cast<const ast::IndexAssignmentNode*>(node))
        {
            return element->getValue();
        }
        if (const auto* superField = dynamic_cast<const ast::SuperMemberAssignmentNode*>(node))
        {
            return superField->getValue();
        }
        const auto* member = dynamic_cast<const ast::MemberAssignmentNode*>(node);
        return member ? member->getValue() : nullptr;
    }

    bool TypeInferenceEngine::askStoredValue(ast::ASTNode* store, ast::ASTNode* value,
                                             bool (TypeInferenceEngine::*question)(ast::ASTNode*) const) const
    {
        NullFlowPreview flow(nullNarrowingTracker, *this);
        ast::utils::AstChildren::forEach(store, [&](ast::ASTNode* part) {
            if (part != value)
            {
                flow.evaluate(part);
            }
        });
        return (this->*question)(value);
    }
}
