#include "ControlFlowCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "ConditionCompiler.hpp"
#include "StatementCleanup.hpp"
#include "UnreachableCode.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../errors/ParseException.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/utils/Reachability.hpp"
#include "../../../token/TokenType.hpp"
#include "../types/NullConditionFacts.hpp"

namespace vm::compiler::visitors
{
    ControlFlowCompiler::ControlFlowCompiler(CompilerContext& context)
        : ctx(context)
        , tryHelper(std::make_unique<TryStatementHelper>(context))
        , exits(context)
    {
    }

    // MYT-271: a branch without braces needs the operand-stack cleanup of a
    // statement as well. What a branch declares is its own.
    void ControlFlowCompiler::compileBranch(ast::ASTNode* branch)
    {
        ctx.variableTracker.beginScope();
        statementCleanup::compileStatement(ctx, branch);
        ctx.variableTracker.endScope();
        ctx.globalRegistry.removeVariablesOutOfScope(ctx.variableTracker.getCurrentScopeDepth());
    }

    // The branch that a literal condition rules out is checked and leaves no code.
    void ControlFlowCompiler::compileDecidedIf(ast::IfNode* node, bool condition)
    {
        auto* taken = condition ? node->getThenStatement() : node->getElseStatement();
        auto* ruledOut = condition ? node->getElseStatement() : node->getThenStatement();
        if (ruledOut)
        {
            const UnreachableCode neverRuns(ctx);
            compileBranch(ruledOut);
        }
        if (taken)
        {
            compileBranch(taken);
        }
    }

    value::Value ControlFlowCompiler::compileIf(ast::IfNode* node)
    {
        if (const auto decided = ast::utils::decidedCondition(node->getCondition()))
        {
            compileDecidedIf(node, *decided);
            return std::monostate{};
        }

        ConditionCompiler::compile(ctx, node->getCondition(), "The condition of 'if'");
        const size_t elseJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_FALSE);

        // MYT-749: each branch starts with what the condition says there; after
        // the `if` holds what both end with. A branch that returns, throws,
        // breaks or continues does not get there (`if (x == null) { return; }`).
        const types::NullConditionFacts facts = types::analyzeNullCondition(node->getCondition());
        const types::NullFlowState afterCondition = ctx.nullNarrowing.state();
        ctx.nullNarrowing.assumeTrue(facts);
        compileBranch(node->getThenStatement());
        const types::NullFlowState afterThen = ctx.nullNarrowing.state();

        ctx.nullNarrowing.setState(afterCondition);
        ctx.nullNarrowing.assumeFalse(facts);
        if (node->getElseStatement())
        {
            const size_t endJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP);
            ctx.emitter.patchJump(elseJump);
            compileBranch(node->getElseStatement());
            ctx.emitter.patchJump(endJump);
        }
        else
        {
            ctx.emitter.patchJump(elseJump);
        }
        ctx.nullNarrowing.join(afterThen);
        return std::monostate{};
    }

    value::Value ControlFlowCompiler::compileCase(ast::CaseNode* node)
    {
        // Case nodes are handled by SwitchNode
        return std::monostate{};
    }

    value::Value ControlFlowCompiler::compileDefaultCase(ast::DefaultCaseNode* node)
    {
        // Default case nodes are handled by SwitchNode
        return std::monostate{};
    }

    value::Value ControlFlowCompiler::compileBreak(ast::BreakNode* node)
    {
        if (!ctx.switchManager.isInSwitch() && !ctx.loopManager.isInLoop()) {
            throw errors::ParseException("Break outside of loop or switch", node->getLocation());
        }
        ctx.nullNarrowing.leaveByBreak();
        exits.leave(control::TryExit::BREAK, node);
        return std::monostate{};
    }

    value::Value ControlFlowCompiler::compileContinue(ast::ContinueNode* node)
    {
        if (!ctx.loopManager.isInLoop()) {
            throw errors::ParseException("Continue outside of loop", node->getLocation());
        }
        ctx.nullNarrowing.leaveByContinue();
        exits.leave(control::TryExit::CONTINUE, node);
        return std::monostate{};
    }

    value::Value ControlFlowCompiler::compileTry(ast::TryNode* node)
    {
        return tryHelper->compileTry(node);
    }

    value::Value ControlFlowCompiler::compileThrow(ast::ThrowNode* node)
    {
        // Compile the exception expression (should evaluate to an object)
        node->getException()->accept(ctx.visitor);

        // Emit THROW instruction with source location
        ctx.emitter.emitWithLocation(bytecode::OpCode::THROW, node);
        ctx.nullNarrowing.leave();

        return std::monostate{};
    }
}
