#include "OperandNullness.hpp"

#include "AstPositionIndex.hpp"

#include "../../../mType/ast/nodes/classes/ConstructorNode.hpp"
#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../../../mType/ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/InstanceOfExpression.hpp"
#include "../../../mType/ast/nodes/expressions/NullNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/statements/AssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/MatchNode.hpp"
#include "../../../mType/ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/SwitchNode.hpp"
#include "../../../mType/vm/compiler/types/OperandKind.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        namespace nodes = ast::nodes::expressions;
        namespace classes = ast::nodes::classes;
        namespace statements = ast::nodes::statements;

        // The last name of `x`, `this.x` or `a.b.x`; empty for any other expression.
        std::string lastName(const ast::ASTNode* node)
        {
            if (auto* variable = dynamic_cast<const nodes::VariableNode*>(node)) return variable->getName();
            if (auto* access = dynamic_cast<const classes::MemberAccessNode*>(node)) return access->getMemberName();
            auto* access = dynamic_cast<const classes::SuperMemberAccessNode*>(node);
            return access ? access->getMemberName() : "";
        }
    }

    bool OperandNullness::mayBeChecked(const std::vector<const ast::ASTNode*>& path, const ast::ASTNode* operand)
    {
        const std::string name = lastName(operand);
        // The result of a call has no name a check could have used.
        if (name.empty() || path.empty()) return false;
        const ast::ASTNode* callable = path.front();
        for (const auto* node : path) {
            const bool isCallable = dynamic_cast<const ast::nodes::functions::FunctionNode*>(node) ||
                                    dynamic_cast<const classes::MethodNode*>(node) ||
                                    dynamic_cast<const classes::ConstructorNode*>(node);
            if (isCallable) callable = node;
        }
        return checks(callable, name, false);
    }

    bool OperandNullness::checks(const ast::ASTNode* node, const std::string& name, bool inTest)
    {
        if ((inTest && lastName(node) == name) || stores(node, name)) return true;
        const bool tests = inTest || isTest(node);
        return forEachChild(node, [&](const ast::ASTNode* child) { return checks(child, name, tests); });
    }

    bool OperandNullness::isTest(const ast::ASTNode* node)
    {
        if (auto* operation = dynamic_cast<const nodes::BinaryExpNode*>(node)) {
            return vm::compiler::types::OperatorTable::isEquality(operation->getOperator());
        }
        return dynamic_cast<const nodes::InstanceOfExpression*>(node) ||
               dynamic_cast<const statements::SwitchNode*>(node) || dynamic_cast<const statements::MatchNode*>(node);
    }

    bool OperandNullness::stores(const ast::ASTNode* node, const std::string& name)
    {
        const ast::ASTNode* value = nullptr;
        if (auto* store = dynamic_cast<const statements::AssignmentNode*>(node)) {
            if (store->getVariableName() != name) return false;
            value = store->getValue();
        } else if (auto* store = dynamic_cast<const statements::MemberAssignmentNode*>(node)) {
            if (store->getMemberName() != name) return false;
            value = store->getValue();
        } else if (auto* store = dynamic_cast<const classes::SuperMemberAssignmentNode*>(node)) {
            if (store->getMemberName() != name) return false;
            value = store->getValue();
        } else {
            return false;
        }
        // `x += 1` is `x = x + 1`: it reads x before it stores.
        auto* operation = dynamic_cast<const nodes::BinaryExpNode*>(value);
        const bool readsItself = operation && lastName(operation->getLeft()) == name;
        return !readsItself && !dynamic_cast<const nodes::NullNode*>(value);
    }
}
