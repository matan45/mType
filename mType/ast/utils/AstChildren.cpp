#include "AstChildren.hpp"

#include <initializer_list>
#include <memory>
#include <typeindex>
#include <unordered_map>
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

        // By node class. Every one derives from ASTNode alone.
        using Table = std::unordered_map<std::type_index, std::function<void(ASTNode*, const Visitor&)>>;

        template <typename Node>
        void add(Table& table, void (*visitChildren)(Node&, const Visitor&))
        {
            table.emplace(typeid(Node), [visitChildren](ASTNode* node, const Visitor& visit) {
                visitChildren(static_cast<Node&>(*node), visit);
            });
        }

        template <typename... Nodes>
        void addLeaves(Table& table)
        {
            (add<Nodes>(table, [](Nodes&, const Visitor&) {}), ...);
        }

        void each(const Visitor& visit, std::initializer_list<ASTNode*> children)
        {
            for (ASTNode* child : children)
            {
                if (child)
                {
                    visit(child);
                }
            }
        }

        template <typename Pointer>
        void all(const Visitor& visit, const std::vector<Pointer>& children)
        {
            for (const auto& child : children)
            {
                if (child)
                {
                    visit(child.get());
                }
            }
        }

        void addDeclarations(Table& table)
        {
            add<ProgramNode>(table, [](auto& n, const Visitor& visit) { all(visit, n.getStatements()); });
            add<BlockNode>(table, [](auto& n, const Visitor& visit) { all(visit, n.getStatements()); });
            add<FunctionNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getBodyPtr()}); });
            add<MethodNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getBodyPtr()}); });
            add<ConstructorNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getBodyPtr()}); });
            add<LambdaNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getBody()}); });
            add<FieldNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getInitialValue()}); });
            add<ClassNode>(table, [](auto& n, const Visitor& visit) {
                all(visit, n.getFields());
                all(visit, n.getConstructors());
                all(visit, n.getMethods());
            });
            // An interface declares no bodies; an imported file is compiled
            // in its own context; annotations hold no code.
            addLeaves<InterfaceNode, ImportNode, AnnotationNode, AnnotationDeclarationNode>(table);
        }

        void addControlFlow(Table& table)
        {
            add<IfNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getCondition(), n.getThenStatement(), n.getElseStatement()});
            });
            add<WhileNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getCondition(), n.getBody()}); });
            add<DoWhileNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getBody(), n.getCondition()}); });
            add<ForNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getInitialization(), n.getCondition(), n.getUpdate(), n.getBody()});
            });
            add<ForEachNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getCollection(), n.getBody()});
            });
            add<TryNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getTryBlock()});
                all(visit, n.getCatchBlocks());
                each(visit, {n.getFinallyBlock()});
            });
            add<CatchNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getBody()}); });
            add<ThrowNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getException()}); });
            add<ReturnNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getReturnValue()}); });
            addLeaves<BreakNode, ContinueNode>(table);
        }

        void addSelections(Table& table)
        {
            add<SwitchNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getExpression()});
                all(visit, n.getCases());
            });
            add<CaseNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getValue()});
                all(visit, n.getStatements());
            });
            add<DefaultCaseNode>(table, [](auto& n, const Visitor& visit) { all(visit, n.getStatements()); });
            add<MatchNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getExpression()});
                all(visit, n.getCases());
            });
            add<MatchCaseNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getValueExpression(), n.getBody()});
            });
            add<MatchDefaultNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getBody()}); });
        }

        void addStoresAndCalls(Table& table)
        {
            add<AssignmentNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getValue()}); });
            add<MemberAssignmentNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getObject(), n.getValue()});
            });
            add<IndexAssignmentNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getObject(), n.getIndex(), n.getValue()});
            });
            add<SuperMemberAssignmentNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getValue()}); });
            add<FunctionCallNode>(table, [](auto& n, const Visitor& visit) { all(visit, n.getArguments()); });
            add<MethodCallNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getObject()});
                all(visit, n.getArguments());
            });
            add<NewNode>(table, [](auto& n, const Visitor& visit) { all(visit, n.getArguments()); });
            add<SuperConstructorCallNode>(table, [](auto& n, const Visitor& visit) { all(visit, n.getArguments()); });
            add<ThisConstructorCallNode>(table, [](auto& n, const Visitor& visit) { all(visit, n.getArguments()); });
            add<SuperMethodCallNode>(table, [](auto& n, const Visitor& visit) { all(visit, n.getArguments()); });
            add<nodes::expressions::LambdaInterfaceInvocationNode>(
                table, [](auto& n, const Visitor& visit) { all(visit, n.getArguments()); });
        }

        void addExpressions(Table& table)
        {
            add<BinaryOpNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getLeft(), n.getRight()}); });
            add<UnaryOpNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getOperand()}); });
            add<TernaryOpNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getCondition(), n.getTrueExpression(), n.getFalseExpression()});
            });
            add<MemberAccessNode>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getObject()}); });
            add<IndexAccessNode>(table, [](auto& n, const Visitor& visit) {
                each(visit, {n.getCollection(), n.getIndex()});
            });
            add<ArrayLiteralNode>(table, [](auto& n, const Visitor& visit) { all(visit, n.getElements()); });
            add<ArrayCreationNode>(table, [](auto& n, const Visitor& visit) { all(visit, n.getSizeExpressions()); });
            add<CastExpression>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getExpression()}); });
            add<InstanceOfExpression>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getExpression()}); });
            add<AwaitExpression>(table, [](auto& n, const Visitor& visit) { each(visit, {n.getExpressionPtr()}); });
            addLeaves<VariableNode, SuperMemberAccessNode, IntegerNode, FloatNode, StringNode, BoolNode, NullNode>(table);
        }

        Table makeTable()
        {
            Table table;
            addDeclarations(table);
            addControlFlow(table);
            addSelections(table);
            addStoresAndCalls(table);
            addExpressions(table);
            return table;
        }
    }

    bool AstChildren::forEach(ast::ASTNode* node, const Visitor& visit)
    {
        static const Table table = makeTable();
        if (!node)
        {
            return true;
        }
        const auto kind = table.find(typeid(*node));
        if (kind == table.end())
        {
            return false;
        }
        kind->second(node, visit);
        return true;
    }
}
