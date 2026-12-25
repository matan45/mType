#include "ControlFlowCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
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
#include "../validation/ReturnPathValidator.hpp"
#include "../types/NullConditionFacts.hpp"

namespace vm::compiler::visitors
{
    ControlFlowCompiler::ControlFlowCompiler(CompilerContext& context)
        : ctx(context)
        , tryHelper(std::make_unique<TryStatementHelper>(context))
        , exits(context)
    {
    }

    value::Value ControlFlowCompiler::compileIf(ast::IfNode* node)
    {
        // Analyze condition for null narrowing (smart casts). Compound
        // short-circuit conditions contribute only facts guaranteed by the
        // selected branch.
        const types::NullConditionFacts conditionFacts = types::analyzeNullCondition(node->getCondition());
        auto* elseStatement = node->getElseStatement();

        if (const auto decided = ast::utils::decidedCondition(node->getCondition()))
        {
            compileBranch(node->getThenStatement(), conditionFacts.whenTrueNonNull, *decided);
            compileBranch(elseStatement, conditionFacts.whenFalseNonNull, !*decided);
            return std::monostate{};
        }

        ConditionCompiler::compile(ctx, node->getCondition(), "The condition of 'if'");
        const size_t elseJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_FALSE);
        compileBranch(node->getThenStatement(), conditionFacts.whenTrueNonNull);
        if (elseStatement)
        {
            const size_t endJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP);
            ctx.emitter.patchJump(elseJump);
            compileBranch(elseStatement, conditionFacts.whenFalseNonNull);
            ctx.emitter.patchJump(endJump);
            return std::monostate{};
        }
        ctx.emitter.patchJump(elseJump);
        narrowAfterGuard(node->getThenStatement(), conditionFacts.whenFalseNonNull);
        return std::monostate{};
    }

    // A branch has its own scope, so its variables don't leak. One that the
    // literal condition never takes (`runs` is false) leaves no code.
    void ControlFlowCompiler::compileBranch(ast::ASTNode* branch, const std::vector<std::string>& nonNull, bool runs)
    {
        ctx.variableTracker.beginScope();
        {
            std::optional<UnreachableCode> neverRuns;
            if (!runs)
            {
                neverRuns.emplace(ctx);
            }
            types::ScopedNullNarrowing narrowing(ctx.nullNarrowing, nonNull);
            // MYT-271: a branch without braces (`if (cond) stmt;`) needs the same
            // operand-stack cleanup that a block applies after each statement.
            // Without this, an assignment body leaks the STORE_LOCAL re-push and
            // a function-call body leaks the return value.
            statementCleanup::compileStatement(ctx, branch);
        }
        ctx.variableTracker.endScope();
        ctx.globalRegistry.removeVariablesOutOfScope(ctx.variableTracker.getCurrentScopeDepth());
    }

    // Guard-clause narrowing: `if (x == null) { return/throw; }` narrows x
    // to non-null for all subsequent code in the enclosing scope.
    // MYT-381: inside a loop, `continue`/`break` also exit the guarded
    // path; break narrows only when it binds to the loop (not a switch).
    void ControlFlowCompiler::narrowAfterGuard(ast::ASTNode* guarded, const std::vector<std::string>& nonNull)
    {
        if (nonNull.empty())
        {
            return;
        }
        const bool breakExits = exits.breakBindsToLoop();   // MYT-384: was inLoop && !isInSwitch()
        const bool leaves = ctx.loopManager.isInLoop()
            ? validation::ReturnPathValidator::pathAlwaysExitsLoopIteration(guarded, breakExits)
            : validation::ReturnPathValidator::pathAlwaysReturns(guarded);
        if (leaves)
        {
            ctx.nullNarrowing.ensureScope();
            for (const auto& varName : nonNull)
            {
                ctx.nullNarrowing.narrowToNonNull(varName);
            }
        }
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
        exits.leave(control::TryExit::BREAK, node);
        return std::monostate{};
    }

    value::Value ControlFlowCompiler::compileContinue(ast::ContinueNode* node)
    {
        if (!ctx.loopManager.isInLoop()) {
            throw errors::ParseException("Continue outside of loop", node->getLocation());
        }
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

        return std::monostate{};
    }
}
