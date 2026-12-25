#include "AstChildren.hpp"

#include <initializer_list>
#include <memory>
#include <vector>
#include "../ASTNode.hpp"
#include "../nodes/annotations/AnnotationNode.hpp"
#include "../nodes/annotations/AnnotationDeclarationNode.hpp"
#include "../nodes/statements/ProgramNode.hpp"
#include "../nodes/statements/BlockNode.hpp"
#include "../nodes/statements/AssignmentNode.hpp"
#include "../nodes/statements/IfNode.hpp"
#include "../nodes/statements/WhileNode.hpp"
#include "../nodes/statements/DoWhileNode.hpp"
#include "../nodes/statements/ForNode.hpp"
#include "../nodes/statements/ForEachNode.hpp"
#include "../nodes/statements/TryNode.hpp"
#include "../nodes/statements/CatchNode.hpp"
#include "../nodes/statements/ThrowNode.hpp"
#include "../nodes/statements/BreakNode.hpp"
#include "../nodes/statements/ContinueNode.hpp"
#include "../nodes/statements/SwitchNode.hpp"
#include "../nodes/statements/CaseNode.hpp"
#include "../nodes/statements/DefaultCaseNode.hpp"
#include "../nodes/statements/MatchNode.hpp"
#include "../nodes/statements/MatchCaseNode.hpp"
#include "../nodes/statements/MatchDefaultNode.hpp"
#include "../nodes/statements/MemberAssignmentNode.hpp"
#include "../nodes/statements/IndexAssignmentNode.hpp"
#include "../nodes/statements/ImportNode.hpp"
#include "../nodes/expressions/VariableNode.hpp"
#include "../nodes/expressions/BinaryExpNode.hpp"
#include "../nodes/expressions/UnaryExpNode.hpp"
#include "../nodes/expressions/TernaryExpNode.hpp"
#include "../nodes/expressions/IntegerNode.hpp"
#include "../nodes/expressions/FloatNode.hpp"
#include "../nodes/expressions/StringNode.hpp"
#include "../nodes/expressions/BoolNode.hpp"
#include "../nodes/expressions/NullNode.hpp"
#include "../nodes/expressions/IndexAccessNode.hpp"
#include "../nodes/expressions/ArrayLiteralNode.hpp"
#include "../nodes/expressions/ArrayCreationNode.hpp"
#include "../nodes/expressions/CastExpression.hpp"
#include "../nodes/expressions/InstanceOfExpression.hpp"
#include "../nodes/expressions/AwaitExpression.hpp"
#include "../nodes/expressions/LambdaNode.hpp"
#include "../nodes/expressions/LambdaInterfaceInvocationNode.hpp"
#include "../nodes/functions/FunctionNode.hpp"
#include "../nodes/functions/FunctionCallNode.hpp"
#include "../nodes/functions/ReturnNode.hpp"
#include "../nodes/classes/ClassNode.hpp"
#include "../nodes/classes/InterfaceNode.hpp"
#include "../nodes/classes/MethodNode.hpp"
#include "../nodes/classes/ConstructorNode.hpp"
#include "../nodes/classes/FieldNode.hpp"
#include "../nodes/classes/MemberAccessNode.hpp"
#include "../nodes/classes/MethodCallNode.hpp"
#include "../nodes/classes/NewNode.hpp"
#include "../nodes/classes/SuperConstructorCallNode.hpp"
#include "../nodes/classes/SuperMemberAccessNode.hpp"
#include "../nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../nodes/classes/SuperMethodCallNode.hpp"
#include "../nodes/classes/ThisConstructorCallNode.hpp"

namespace ast::utils
{
    namespace
    {
        using namespace ast;
        using Visitor = AstChildren::Visitor;

        bool each(const Visitor& visit, std::initializer_list<ASTNode*> children)
        {
            for (ASTNode* child : children)
            {
                if (child)
                {
                    visit(child);
                }
            }
            return true;
        }

        template <typename Pointer>
        bool all(const Visitor& visit, const std::vector<Pointer>& children)
        {
            for (const auto& child : children)
            {
                if (child)
                {
                    visit(child.get());
                }
            }
            return true;
        }

        bool declarations(ASTNode* node, const Visitor& visit)
        {
            if (auto* n = dynamic_cast<ProgramNode*>(node)) return all(visit, n->getStatements());
            if (auto* n = dynamic_cast<BlockNode*>(node)) return all(visit, n->getStatements());
            if (auto* n = dynamic_cast<FunctionNode*>(node)) return each(visit, {n->getBodyPtr()});
            if (auto* n = dynamic_cast<MethodNode*>(node)) return each(visit, {n->getBodyPtr()});
            if (auto* n = dynamic_cast<ConstructorNode*>(node)) return each(visit, {n->getBodyPtr()});
            if (auto* n = dynamic_cast<LambdaNode*>(node)) return each(visit, {n->getBody()});
            if (auto* n = dynamic_cast<FieldNode*>(node)) return each(visit, {n->getInitialValue()});
            if (auto* n = dynamic_cast<ClassNode*>(node))
            {
                return all(visit, n->getFields()) && all(visit, n->getConstructors()) && all(visit, n->getMethods());
            }
            // An interface declares no bodies; an imported file is compiled
            // in its own context; annotations hold no code.
            return dynamic_cast<InterfaceNode*>(node) || dynamic_cast<ImportNode*>(node) ||
                   dynamic_cast<AnnotationNode*>(node) || dynamic_cast<AnnotationDeclarationNode*>(node);
        }

        bool controlFlow(ASTNode* node, const Visitor& visit)
        {
            if (auto* n = dynamic_cast<IfNode*>(node))
            {
                return each(visit, {n->getCondition(), n->getThenStatement(), n->getElseStatement()});
            }
            if (auto* n = dynamic_cast<WhileNode*>(node)) return each(visit, {n->getCondition(), n->getBody()});
            if (auto* n = dynamic_cast<DoWhileNode*>(node)) return each(visit, {n->getBody(), n->getCondition()});
            if (auto* n = dynamic_cast<ForNode*>(node))
            {
                return each(visit, {n->getInitialization(), n->getCondition(), n->getUpdate(), n->getBody()});
            }
            if (auto* n = dynamic_cast<ForEachNode*>(node)) return each(visit, {n->getCollection(), n->getBody()});
            if (auto* n = dynamic_cast<TryNode*>(node))
            {
                return each(visit, {n->getTryBlock()}) && all(visit, n->getCatchBlocks()) &&
                       each(visit, {n->getFinallyBlock()});
            }
            if (auto* n = dynamic_cast<CatchNode*>(node)) return each(visit, {n->getBody()});
            if (auto* n = dynamic_cast<SwitchNode*>(node)) return each(visit, {n->getExpression()}) && all(visit, n->getCases());
            if (auto* n = dynamic_cast<CaseNode*>(node)) return each(visit, {n->getValue()}) && all(visit, n->getStatements());
            if (auto* n = dynamic_cast<DefaultCaseNode*>(node)) return all(visit, n->getStatements());
            if (auto* n = dynamic_cast<MatchNode*>(node)) return each(visit, {n->getExpression()}) && all(visit, n->getCases());
            if (auto* n = dynamic_cast<MatchCaseNode*>(node)) return each(visit, {n->getValueExpression(), n->getBody()});
            if (auto* n = dynamic_cast<MatchDefaultNode*>(node)) return each(visit, {n->getBody()});
            if (auto* n = dynamic_cast<ThrowNode*>(node)) return each(visit, {n->getException()});
            if (auto* n = dynamic_cast<ReturnNode*>(node)) return each(visit, {n->getReturnValue()});
            return dynamic_cast<BreakNode*>(node) || dynamic_cast<ContinueNode*>(node);
        }

        bool storesAndCalls(ASTNode* node, const Visitor& visit)
        {
            if (auto* n = dynamic_cast<AssignmentNode*>(node)) return each(visit, {n->getValue()});
            if (auto* n = dynamic_cast<MemberAssignmentNode*>(node)) return each(visit, {n->getObject(), n->getValue()});
            if (auto* n = dynamic_cast<IndexAssignmentNode*>(node))
            {
                return each(visit, {n->getObject(), n->getIndex(), n->getValue()});
            }
            if (auto* n = dynamic_cast<SuperMemberAssignmentNode*>(node)) return each(visit, {n->getValue()});
            if (auto* n = dynamic_cast<FunctionCallNode*>(node)) return all(visit, n->getArguments());
            if (auto* n = dynamic_cast<MethodCallNode*>(node))
            {
                return each(visit, {n->getObject()}) && all(visit, n->getArguments());
            }
            if (auto* n = dynamic_cast<NewNode*>(node)) return all(visit, n->getArguments());
            if (auto* n = dynamic_cast<SuperConstructorCallNode*>(node)) return all(visit, n->getArguments());
            if (auto* n = dynamic_cast<ThisConstructorCallNode*>(node)) return all(visit, n->getArguments());
            if (auto* n = dynamic_cast<SuperMethodCallNode*>(node)) return all(visit, n->getArguments());
            if (auto* n = dynamic_cast<nodes::expressions::LambdaInterfaceInvocationNode*>(node))
            {
                return all(visit, n->getArguments());
            }
            return false;
        }

        bool expressions(ASTNode* node, const Visitor& visit)
        {
            if (auto* n = dynamic_cast<BinaryOpNode*>(node)) return each(visit, {n->getLeft(), n->getRight()});
            if (auto* n = dynamic_cast<UnaryOpNode*>(node)) return each(visit, {n->getOperand()});
            if (auto* n = dynamic_cast<TernaryOpNode*>(node))
            {
                return each(visit, {n->getCondition(), n->getTrueExpression(), n->getFalseExpression()});
            }
            if (auto* n = dynamic_cast<MemberAccessNode*>(node)) return each(visit, {n->getObject()});
            if (auto* n = dynamic_cast<IndexAccessNode*>(node)) return each(visit, {n->getCollection(), n->getIndex()});
            if (auto* n = dynamic_cast<ArrayLiteralNode*>(node)) return all(visit, n->getElements());
            if (auto* n = dynamic_cast<ArrayCreationNode*>(node)) return all(visit, n->getSizeExpressions());
            if (auto* n = dynamic_cast<CastExpression*>(node)) return each(visit, {n->getExpression()});
            if (auto* n = dynamic_cast<InstanceOfExpression*>(node)) return each(visit, {n->getExpression()});
            if (auto* n = dynamic_cast<AwaitExpression*>(node)) return each(visit, {n->getExpressionPtr()});
            // Leaves.
            return dynamic_cast<VariableNode*>(node) || dynamic_cast<SuperMemberAccessNode*>(node) ||
                   dynamic_cast<IntegerNode*>(node) || dynamic_cast<FloatNode*>(node) ||
                   dynamic_cast<StringNode*>(node) || dynamic_cast<BoolNode*>(node) ||
                   dynamic_cast<NullNode*>(node);
        }
    }

    bool AstChildren::forEach(ast::ASTNode* node, const Visitor& visit)
    {
        if (!node)
        {
            return true;
        }
        return declarations(node, visit) || controlFlow(node, visit) || storesAndCalls(node, visit) ||
               expressions(node, visit);
    }
}
