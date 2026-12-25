#include "EffectScan.hpp"

#include "../../../ast/utils/AstChildren.hpp"
#include "../types/BoxOperatorPlan.hpp"
#include "../types/TypeInferenceEngine.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/LambdaInterfaceInvocationNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/IndexAssignmentNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../token/TokenType.hpp"

namespace vm::compiler::analysis
{
    namespace
    {
        using namespace ast;

        bool stores(ASTNode* node)
        {
            if (auto* unary = dynamic_cast<UnaryOpNode*>(node))
            {
                return unary->getOperator() == token::TokenType::INCREMENT ||
                       unary->getOperator() == token::TokenType::DECREMENT;
            }
            return dynamic_cast<AssignmentNode*>(node) || dynamic_cast<MemberAssignmentNode*>(node) ||
                   dynamic_cast<IndexAssignmentNode*>(node) || dynamic_cast<SuperMemberAssignmentNode*>(node);
        }

        bool runsOtherCode(ASTNode* node)
        {
            return dynamic_cast<FunctionCallNode*>(node) || dynamic_cast<MethodCallNode*>(node) ||
                   dynamic_cast<SuperMethodCallNode*>(node) || dynamic_cast<NewNode*>(node) ||
                   dynamic_cast<AwaitExpression*>(node) ||
                   dynamic_cast<nodes::expressions::LambdaInterfaceInvocationNode*>(node);
        }
    }

    EffectScan::EffectScan(const types::TypeInferenceEngine& inference)
        : typeInference(inference)
    {
    }

    bool EffectScan::mayChangeState(ast::ASTNode* expression) const
    {
        if (!expression || dynamic_cast<LambdaNode*>(expression))
        {
            return false;
        }
        if (stores(expression) || runsOtherCode(expression) ||
            callsToString(dynamic_cast<BinaryOpNode*>(expression)))
        {
            return true;
        }
        bool found = false;
        const bool known = ast::utils::AstChildren::forEach(expression, [&](ASTNode* child) {
            found = found || mayChangeState(child);
        });
        return found || !known;
    }

    bool EffectScan::callsToString(ast::BinaryOpNode* operation) const
    {
        if (!operation || operation->getOperator() != token::TokenType::PLUS)
        {
            return false;
        }
        const auto isObject = [&](ASTNode* operand) {
            return typeInference.inferExpressionType(operand) == value::ValueType::OBJECT &&
                   !types::isBoxClass(typeInference.inferExpressionClassName(operand));
        };
        return isObject(operation->getLeft()) || isObject(operation->getRight());
    }
}
