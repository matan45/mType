#include "ControlFlowCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include "ConditionCompiler.hpp"
#include "StatementCleanup.hpp"
#include "UnreachableCode.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/utils/Reachability.hpp"
#include "../../../token/TokenType.hpp"
#include "../types/NullAssignmentScan.hpp"
#include "../types/NullConditionFacts.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        // A loop on the literal `false` is checked and leaves no code.
        void leaveOutIfNeverRun(std::optional<UnreachableCode>& loop, CompilerContext& ctx, ast::ASTNode* condition)
        {
            if (ast::utils::decidedCondition(condition) == false)
            {
                loop.emplace(ctx);
            }
        }

        // What the condition of a loop says about null; none is always true.
        // The body is checked as one that runs, also behind a `false`.
        types::NullConditionFacts loopFacts(ast::ASTNode* condition)
        {
            types::NullConditionFacts facts = types::analyzeNullCondition(condition);
            facts.neverFalse = facts.neverFalse || !condition;
            facts.neverTrue = false;
            return facts;
        }
    }

    // A loop ends when its condition is false or by a break.
    void ControlFlowCompiler::leaveLoop(const types::NullFlowState& afterCondition,
                                        const types::NullConditionFacts& facts)
    {
        const auto jump = ctx.nullNarrowing.exitJump();
        ctx.nullNarrowing.setState(afterCondition);
        ctx.nullNarrowing.assumeFalse(facts);
        ctx.nullNarrowing.join(jump.breaks);
    }

    value::Value ControlFlowCompiler::compileWhile(ast::WhileNode* node)
    {
        std::optional<UnreachableCode> neverRuns;
        leaveOutIfNeverRun(neverRuns, ctx, node->getCondition());
        // MYT-608: what the loop assigns is unknown at its condition.
        ctx.nullNarrowing.invalidate(types::NullAssignmentScan::keysAssignedIn({node->getCondition(), node->getBody()}));
        // Emit LOOP_START marker for optimization passes
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOOP_START, node);

        size_t loopStart = ctx.program.getCurrentOffset();

        ConditionCompiler::compile(ctx, node->getCondition(), "The condition of 'while'");

        // Jump to end if condition is false
        size_t exitJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_FALSE);

        ctx.loopManager.enterLoop(loopStart);

        const types::NullConditionFacts facts = loopFacts(node->getCondition());
        const types::NullFlowState afterCondition = ctx.nullNarrowing.state();
        ctx.nullNarrowing.assumeTrue(facts);
        ctx.nullNarrowing.enterJump(types::NullNarrowingTracker::Jump::Kind::Loop);
        compileBranch(node->getBody());
        leaveLoop(afterCondition, facts);

        // Jump back to start
        ctx.emitter.emitLoop(loopStart);

        ctx.emitter.emitWithLocation(bytecode::OpCode::LOOP_END, node);

        // Exit loop and patch jumps
        ctx.emitter.patchJump(exitJump);
        for (size_t breakJump : ctx.loopManager.getBreakJumps()) {
            ctx.emitter.patchJump(breakJump);
        }
        for (size_t continueJump : ctx.loopManager.getContinueJumps()) {
            ctx.program.patchJump(continueJump, static_cast<uint64_t>(loopStart));
        }
        ctx.loopManager.exitLoop();

        return std::monostate{};
    }

    value::Value ControlFlowCompiler::compileDoWhile(ast::DoWhileNode* node)
    {
        // MYT-608: what the loop assigns is unknown at its next iteration.
        ctx.nullNarrowing.invalidate(types::NullAssignmentScan::keysAssignedIn({node->getBody(), node->getCondition()}));
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOOP_START, node);

        size_t loopStart = ctx.program.getCurrentOffset();

        ctx.loopManager.enterLoop(loopStart);

        ctx.nullNarrowing.enterJump(types::NullNarrowingTracker::Jump::Kind::Loop);
        compileBranch(node->getBody());
        // The condition runs after the body and after a `continue` (MYT-749).
        const auto jump = ctx.nullNarrowing.exitJump();
        ctx.nullNarrowing.join(jump.continues);

        // MYT-383: continue in a do-while must jump to the condition, not the
        // body start (loopStart). The condition is emitted after the body with
        // no separate label, so record its offset here for the continue patch.
        size_t conditionStart = ctx.program.getCurrentOffset();

        ConditionCompiler::compile(ctx, node->getCondition(), "The condition of 'do ... while'");
        ctx.nullNarrowing.assumeFalse(types::analyzeNullCondition(node->getCondition()));
        ctx.nullNarrowing.join(jump.breaks);

        // Jump back to start if condition is true
        size_t continueJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_TRUE);
        ctx.program.patchJump(continueJump, static_cast<uint64_t>(loopStart));

        ctx.emitter.emitWithLocation(bytecode::OpCode::LOOP_END, node);

        // Exit loop and patch jumps
        for (size_t breakJump : ctx.loopManager.getBreakJumps()) {
            ctx.emitter.patchJump(breakJump);
        }
        for (size_t contJump : ctx.loopManager.getContinueJumps()) {
            ctx.program.patchJump(contJump, static_cast<uint64_t>(conditionStart));
        }
        ctx.loopManager.exitLoop();

        return std::monostate{};
    }

    value::Value ControlFlowCompiler::compileFor(ast::ForNode* node)
    {
        ctx.variableTracker.beginScope();

        // Compile initializer. STORE_LOCAL / STORE_VAR / SET_FIELD re-push the
        // stored value at runtime (for expression-context cascades like
        // `int x = (a = 5)`), so the init site needs a POP in statement
        // context. MYT-271: also covers Path A (function-call initializer)
        // via the shared helper — mirrors the update-path POP below.
        if (node->getInitialization()) {
            statementCleanup::compileStatement(ctx, node->getInitialization());
        }
        compileForLoop(node);

        ctx.variableTracker.endScope();
        ctx.globalRegistry.removeVariablesOutOfScope(ctx.variableTracker.getCurrentScopeDepth());

        return std::monostate{};
    }

    void ControlFlowCompiler::compileForLoop(ast::ForNode* node)
    {
        std::optional<UnreachableCode> neverRuns;
        leaveOutIfNeverRun(neverRuns, ctx, node->getCondition());

        // MYT-608: what the loop assigns is unknown at its condition.
        const std::vector<std::string> assignedInBody = types::NullAssignmentScan::keysAssignedIn({node->getBody()});
        ctx.nullNarrowing.invalidate(assignedInBody);
        ctx.nullNarrowing.invalidate(
            types::NullAssignmentScan::keysAssignedIn({node->getCondition(), node->getUpdate()}));

        ctx.emitter.emitWithLocation(bytecode::OpCode::LOOP_START, node);

        size_t loopStart = ctx.program.getCurrentOffset();

        // Compile condition
        const types::NullConditionFacts facts = loopFacts(node->getCondition());
        if (node->getCondition()) {
            ConditionCompiler::compile(ctx, node->getCondition(), "The condition of 'for'");
        } else {
            // No condition means infinite loop
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_BOOL, 1, node);
        }

        size_t exitJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_FALSE);

        // Jump over increment to body
        size_t bodyJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP);

        // Increment location (continue jumps here)
        size_t incrementStart = ctx.program.getCurrentOffset();
        // MYT-749: the update runs after the body, which had the condition true.
        const types::NullFlowState afterCondition = ctx.nullNarrowing.state();
        ctx.nullNarrowing.assumeTrue(facts);
        const types::NullFlowState beforeBody = ctx.nullNarrowing.state();
        ctx.nullNarrowing.invalidate(assignedInBody);
        // MYT-633: nothing reads the update's value, so it is compiled as a
        // statement: `i++` in its short form, which the loop-header fusions
        // match, and a store into an array or a static field, which leaves
        // nothing, without a POP.
        statementCleanup::compileStatement(ctx, node->getUpdate());

        // Jump back to condition
        ctx.emitter.emitLoop(loopStart);

        // Body starts here
        ctx.emitter.patchJump(bodyJump);

        ctx.loopManager.enterLoop(loopStart, incrementStart);

        // Compile body
        // MYT-271: braceless for-bodies need the same cleanup as braced.
        ctx.nullNarrowing.setState(beforeBody);
        ctx.nullNarrowing.enterJump(types::NullNarrowingTracker::Jump::Kind::Loop);
        if (node->getBody()) {
            statementCleanup::compileStatement(ctx, node->getBody());
        }
        leaveLoop(afterCondition, facts);

        // Jump to increment
        ctx.emitter.emitLoop(incrementStart);

        ctx.emitter.emitWithLocation(bytecode::OpCode::LOOP_END, node);

        // Exit loop and patch jumps
        ctx.emitter.patchJump(exitJump);
        for (size_t breakJump : ctx.loopManager.getBreakJumps()) {
            ctx.emitter.patchJump(breakJump);
        }
        for (size_t continueJump : ctx.loopManager.getContinueJumps()) {
            ctx.program.patchJump(continueJump, static_cast<uint64_t>(incrementStart));
        }
        ctx.loopManager.exitLoop();
    }
}
