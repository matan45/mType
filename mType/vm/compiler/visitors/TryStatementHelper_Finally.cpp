#include "TryStatementHelper.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/utils/AstChildren.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/statements/DoWhileNode.hpp"
#include "../../../ast/nodes/statements/ForEachNode.hpp"
#include "../../../ast/nodes/statements/ForNode.hpp"
#include "../../../ast/nodes/statements/WhileNode.hpp"

namespace vm::compiler::visitors
{
    using control::TryExit;

    TryStatementHelper::FinallyLocals::FinallyLocals(CompilerContext& ctx, ast::ASTNode* site)
        : exit(ctx, "$finally_exit", site), result(ctx, "$finally_result", site), thrown(ctx, "$finally_thrown", site)
    {
    }

    // A lambda has a frame of its own: its loops do not count.
    bool TryStatementHelper::hasLoop(ast::ASTNode* node)
    {
        if (!node || dynamic_cast<ast::LambdaNode*>(node))
        {
            return false;
        }
        if (dynamic_cast<ast::ForNode*>(node) || dynamic_cast<ast::ForEachNode*>(node) ||
            dynamic_cast<ast::WhileNode*>(node) || dynamic_cast<ast::DoWhileNode*>(node))
        {
            return true;
        }
        bool found = false;
        const bool known = ast::utils::AstChildren::forEach(node, [&](ast::ASTNode* child) {
            found = found || hasLoop(child);
        });
        return found || !known;
    }

    size_t TryStatementHelper::compileFinally(ast::BlockNode* block,
                                              const control::ExceptionContextManager::FinallyEntry& entry,
                                              const FinallyLocals& locals)
    {
        const size_t thrownOffset = ctx.program.getCurrentOffset();
        ctx.emitter.emitWithLocation(bytecode::OpCode::FINALLY,
                                     static_cast<uint64_t>(ctx.loopManager.getCurrentStackScopeDepth()), block);
        locals.thrown.keep();
        if (entry.blockHasLoop)
        {
            exits.clear(entry.resultSlot, block);
        }
        pushExit(TryExit::THROWN, block);
        locals.exit.keep();

        for (const size_t jump : entry.jumps)
        {
            ctx.emitter.patchJump(jump);
        }
        compileInScope(block);

        // An exception is asked for last: it is the rare way in.
        for (const TryExit exit : entry.exits)
        {
            if (exit != TryExit::NEXT)
            {
                compileExit(exit, locals, block);
            }
        }
        compileExit(TryExit::THROWN, locals, block);
        return thrownOffset;
    }

    void TryStatementHelper::compileExit(TryExit exit, const FinallyLocals& locals, ast::BlockNode* block)
    {
        locals.exit.load();
        pushExit(exit, block);
        ctx.emitter.emitWithLocation(bytecode::OpCode::EQ, block);
        const size_t otherwise = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_FALSE);
        if (exit == TryExit::THROWN)
        {
            locals.thrown.load();
            ctx.emitter.emitWithLocation(bytecode::OpCode::RETHROW, block);
        }
        else
        {
            if (exit == TryExit::RETURN)
            {
                locals.result.load();
            }
            exits.leave(exit, block);
        }
        ctx.emitter.patchJump(otherwise);
    }

    void TryStatementHelper::pushExit(TryExit exit, ast::ASTNode* node)
    {
        const size_t index = ctx.program.getConstantPool().addInteger(static_cast<int64_t>(exit));
        ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_INT, static_cast<uint64_t>(index), node);
    }
}
