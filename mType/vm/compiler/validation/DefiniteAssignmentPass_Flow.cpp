#include "DefiniteAssignmentPass.hpp"

#include <algorithm>
#include <utility>
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/functions/ReturnNode.hpp"
#include "../../../ast/nodes/statements/BreakNode.hpp"
#include "../../../ast/nodes/statements/CaseNode.hpp"
#include "../../../ast/nodes/statements/CatchNode.hpp"
#include "../../../ast/nodes/statements/ContinueNode.hpp"
#include "../../../ast/nodes/statements/DefaultCaseNode.hpp"
#include "../../../ast/nodes/statements/DoWhileNode.hpp"
#include "../../../ast/nodes/statements/ForEachNode.hpp"
#include "../../../ast/nodes/statements/ForNode.hpp"
#include "../../../ast/nodes/statements/IfNode.hpp"
#include "../../../ast/nodes/statements/MatchCaseNode.hpp"
#include "../../../ast/nodes/statements/MatchDefaultNode.hpp"
#include "../../../ast/nodes/statements/MatchNode.hpp"
#include "../../../ast/nodes/statements/SwitchNode.hpp"
#include "../../../ast/nodes/statements/ThrowNode.hpp"
#include "../../../ast/nodes/statements/TryNode.hpp"
#include "../../../ast/nodes/statements/WhileNode.hpp"
#include "../../../token/TokenType.hpp"

// How control flow splits and joins what is assigned.
namespace vm::compiler::validation
{
    namespace
    {
        AssignmentFlow joined(AssignmentFlow left, const AssignmentFlow& right)
        {
            left.join(right);
            return left;
        }
    }

    bool DefiniteAssignmentPass::visitBranch(ast::ASTNode* node)
    {
        if (auto* ifNode = dynamic_cast<ast::IfNode*>(node))
        {
            visitIf(*ifNode);
        }
        else if (auto* ternary = dynamic_cast<ast::TernaryOpNode*>(node))
        {
            visitTernary(*ternary);
        }
        else if (auto* switchNode = dynamic_cast<ast::SwitchNode*>(node))
        {
            visitSwitch(*switchNode);
        }
        else if (auto* match = dynamic_cast<ast::MatchNode*>(node))
        {
            visitMatch(*match);
        }
        else if (auto* tryNode = dynamic_cast<ast::TryNode*>(node))
        {
            visitTry(*tryNode);
        }
        else if (dynamic_cast<ast::BinaryOpNode*>(node) || dynamic_cast<ast::UnaryOpNode*>(node))
        {
            const Outcomes outcomes = visitCondition(node);
            frame.flow = joined(outcomes.whenTrue, outcomes.whenFalse);
        }
        else
        {
            return false;
        }
        return true;
    }

    bool DefiniteAssignmentPass::visitLoop(ast::ASTNode* node)
    {
        if (auto* whileNode = dynamic_cast<ast::WhileNode*>(node))
        {
            visitWhile(whileNode->getCondition(), nullptr, whileNode->getBody());
        }
        else if (auto* forNode = dynamic_cast<ast::ForNode*>(node))
        {
            frame.scopes.emplace_back();
            visit(forNode->getInitialization());
            visitWhile(forNode->getCondition(), forNode->getUpdate(), forNode->getBody());
            frame.scopes.pop_back();
        }
        else if (auto* doWhile = dynamic_cast<ast::DoWhileNode*>(node))
        {
            visitDoWhile(*doWhile);
        }
        else if (auto* forEach = dynamic_cast<ast::ForEachNode*>(node))
        {
            visitForEach(*forEach);
        }
        else
        {
            return false;
        }
        return true;
    }

    bool DefiniteAssignmentPass::visitJump(ast::ASTNode* node)
    {
        auto& targets = frame.targets;
        if (auto* returned = dynamic_cast<ast::ReturnNode*>(node))
        {
            visit(returned->getReturnValue());
        }
        else if (auto* thrown = dynamic_cast<ast::ThrowNode*>(node))
        {
            visit(thrown->getException());
        }
        else if (dynamic_cast<ast::BreakNode*>(node))
        {
            if (!targets.empty())
            {
                targets.back().breaks.join(frame.flow);
            }
        }
        else if (dynamic_cast<ast::ContinueNode*>(node))
        {
            const auto loop = std::find_if(targets.rbegin(), targets.rend(),
                                           [](const JumpTarget& target) { return target.isLoop; });
            if (loop != targets.rend())
            {
                loop->continues.join(frame.flow);
            }
        }
        else
        {
            return false;
        }
        frame.flow.clear();
        return true;
    }

    void DefiniteAssignmentPass::visitIf(const ast::IfNode& node)
    {
        Outcomes outcomes = visitCondition(node.getCondition());
        frame.flow = std::move(outcomes.whenTrue);
        visitScoped(node.getThenStatement());
        std::swap(frame.flow, outcomes.whenFalse);
        visitScoped(node.getElseStatement());
        frame.flow.join(outcomes.whenFalse);
    }

    void DefiniteAssignmentPass::visitTernary(const ast::TernaryOpNode& node)
    {
        Outcomes outcomes = visitCondition(node.getCondition());
        frame.flow = std::move(outcomes.whenTrue);
        visit(node.getTrueExpression());
        std::swap(frame.flow, outcomes.whenFalse);
        visit(node.getFalseExpression());
        frame.flow.join(outcomes.whenFalse);
    }

    void DefiniteAssignmentPass::visitSwitch(const ast::SwitchNode& node)
    {
        visit(node.getExpression());
        const AssignmentFlow start = frame.flow;
        bool hasDefault = false;
        frame.targets.push_back({false});
        frame.scopes.emplace_back();
        frame.flow.clear();
        for (const auto& arm : node.getCases())
        {
            const AssignmentFlow fallenThrough = frame.flow;
            enterCase(start);
            auto* caseNode = dynamic_cast<ast::CaseNode*>(arm.get());
            if (caseNode)
            {
                visit(caseNode->getValue());
            }
            frame.flow.join(fallenThrough);
            if (caseNode)
            {
                visitAll(caseNode->getStatements());
            }
            else if (auto* defaultNode = dynamic_cast<ast::DefaultCaseNode*>(arm.get()))
            {
                hasDefault = true;
                visitAll(defaultNode->getStatements());
            }
        }
        frame.scopes.pop_back();
        frame.flow.join(frame.targets.back().breaks);
        frame.targets.pop_back();
        if (!hasDefault)
        {
            frame.flow.join(start);
        }
    }

    // `start` is the flow before the switch. A variable an earlier case
    // declares is in scope, unassigned.
    void DefiniteAssignmentPass::enterCase(const AssignmentFlow& start)
    {
        frame.flow = start;
        Scope& cases = frame.scopes.back();
        cases.caseStart = ++clock;
        for (const auto& [name, index] : cases.variables)
        {
            if (start.reachable && index < variables.size())
            {
                frame.flow.unassigned.insert(index);
            }
        }
    }

    void DefiniteAssignmentPass::visitMatch(const ast::MatchNode& node)
    {
        visit(node.getExpression());
        const AssignmentFlow start = frame.flow;
        AssignmentFlow end = AssignmentFlow::unreachable();
        bool hasDefault = false;
        for (const auto& arm : node.getCases())
        {
            frame.flow = start;
            frame.scopes.emplace_back();
            if (auto* matchCase = dynamic_cast<ast::MatchCaseNode*>(arm.get()))
            {
                visit(matchCase->getValueExpression());
                declareAssigned(matchCase->getBindingName());
                visit(matchCase->getBody());
            }
            else if (auto* matchDefault = dynamic_cast<ast::MatchDefaultNode*>(arm.get()))
            {
                hasDefault = true;
                visit(matchDefault->getBody());
            }
            frame.scopes.pop_back();
            end.join(frame.flow);
        }
        frame.flow = hasDefault ? end : joined(end, start);
    }

    void DefiniteAssignmentPass::visitTry(const ast::TryNode& node)
    {
        const AssignmentFlow before = frame.flow;
        const std::vector<JumpTarget> outer = frame.targets;
        if (node.getFinallyBlock())
        {
            // Jumps out of the try run the finally block first.
            for (auto& target : frame.targets)
            {
                target = {target.isLoop};
            }
        }
        visitScoped(node.getTryBlock());
        AssignmentFlow end = frame.flow;
        for (const auto& handler : node.getCatchBlocks())
        {
            // The exception may come before anything the try assigns.
            frame.flow = before;
            frame.scopes.emplace_back();
            declareAssigned(handler->getVariableName());
            visit(handler->getBody());
            frame.scopes.pop_back();
            end.join(frame.flow);
        }
        frame.flow = std::move(end);
        if (node.getFinallyBlock())
        {
            visitFinally(node.getFinallyBlock(), before, outer);
        }
    }

    void DefiniteAssignmentPass::visitFinally(ast::ASTNode* finallyBlock, const AssignmentFlow& before,
                                              std::vector<JumpTarget> outer)
    {
        const AssignmentFlow end = std::exchange(frame.flow, before);
        const auto passing = std::exchange(frame.targets, std::move(outer));
        visitScoped(finallyBlock);
        const AssignmentFlow after = frame.flow;
        const auto through = [&](AssignmentFlow path) {
            if (!after.reachable)
            {
                return AssignmentFlow::unreachable();
            }
            for (const size_t index : before.unassigned)
            {
                if (after.unassigned.count(index) == 0)
                {
                    path.unassigned.erase(index);
                }
            }
            return path;
        };
        for (size_t i = 0; i < passing.size(); ++i)
        {
            frame.targets[i].breaks.join(through(passing[i].breaks));
            frame.targets[i].continues.join(through(passing[i].continues));
        }
        frame.flow = through(end);
    }

    DefiniteAssignmentPass::JumpTarget DefiniteAssignmentPass::visitLoopBody(ast::ASTNode* body)
    {
        frame.targets.push_back({true});
        visitScoped(body);
        JumpTarget target = std::move(frame.targets.back());
        frame.targets.pop_back();
        return target;
    }

    void DefiniteAssignmentPass::visitWhile(ast::ASTNode* condition, ast::ASTNode* update, ast::ASTNode* body)
    {
        frame.repeats.push_back(++clock);
        Outcomes outcomes = condition ? visitCondition(condition)
                                      : Outcomes{frame.flow, AssignmentFlow::unreachable()};
        frame.flow = std::move(outcomes.whenTrue);
        const JumpTarget jumps = visitLoopBody(body);
        frame.flow.join(jumps.continues);
        visit(update);
        frame.flow = joined(std::move(outcomes.whenFalse), jumps.breaks);
        frame.repeats.pop_back();
    }

    void DefiniteAssignmentPass::visitDoWhile(const ast::DoWhileNode& node)
    {
        frame.repeats.push_back(++clock);
        const JumpTarget jumps = visitLoopBody(node.getBody());
        frame.flow.join(jumps.continues);
        frame.flow = joined(visitCondition(node.getCondition()).whenFalse, jumps.breaks);
        frame.repeats.pop_back();
    }

    void DefiniteAssignmentPass::visitForEach(const ast::ForEachNode& node)
    {
        visit(node.getCollection());
        const AssignmentFlow before = frame.flow;  // the source may be empty
        frame.repeats.push_back(++clock);
        frame.scopes.emplace_back();
        declareAssigned(node.getVariableName());
        visitLoopBody(node.getBody());
        frame.scopes.pop_back();
        frame.repeats.pop_back();
        frame.flow = before;
    }

    DefiniteAssignmentPass::Outcomes DefiniteAssignmentPass::visitCondition(ast::ASTNode* condition)
    {
        if (auto* literal = dynamic_cast<ast::BoolNode*>(condition))
        {
            const auto never = AssignmentFlow::unreachable();
            return literal->getValue() ? Outcomes{frame.flow, never} : Outcomes{never, frame.flow};
        }
        if (auto* binary = dynamic_cast<ast::BinaryOpNode*>(condition))
        {
            const auto op = binary->getOperator();
            if (op == token::TokenType::AND || op == token::TokenType::OR)
            {
                return visitLogical(binary->getLeft(), binary->getRight(), op == token::TokenType::AND);
            }
            visit(binary->getLeft());
            visit(binary->getRight());
        }
        else if (auto* unary = dynamic_cast<ast::UnaryOpNode*>(condition))
        {
            if (unary->getOperator() == token::TokenType::NOT)
            {
                Outcomes outcomes = visitCondition(unary->getOperand());
                std::swap(outcomes.whenTrue, outcomes.whenFalse);
                return outcomes;
            }
            visit(unary->getOperand());
        }
        else
        {
            visit(condition);
        }
        return {frame.flow, frame.flow};
    }

    // The right side runs only when the left one does not decide the result.
    DefiniteAssignmentPass::Outcomes DefiniteAssignmentPass::visitLogical(ast::ASTNode* left, ast::ASTNode* right,
                                                                         bool isAnd)
    {
        const Outcomes first = visitCondition(left);
        frame.flow = isAnd ? first.whenTrue : first.whenFalse;
        const Outcomes second = visitCondition(right);
        return isAnd ? Outcomes{second.whenTrue, joined(first.whenFalse, second.whenFalse)}
                     : Outcomes{joined(first.whenTrue, second.whenTrue), second.whenFalse};
    }
}
