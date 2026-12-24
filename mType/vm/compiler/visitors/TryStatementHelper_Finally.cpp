#include "TryStatementHelper.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"

namespace vm::compiler::visitors
{
    using control::TryExit;

    TryStatementHelper::FinallyLocals::FinallyLocals(CompilerContext& ctx, ast::ASTNode* site)
        : exit(ctx, "$finally_exit", site), result(ctx, "$finally_result", site), thrown(ctx, "$finally_thrown", site)
    {
    }

    size_t TryStatementHelper::compileFinally(ast::BlockNode* block,
                                              const control::ExceptionContextManager::FinallyEntry& entry,
                                              const FinallyLocals& locals)
    {
        const size_t thrownOffset = ctx.program.getCurrentOffset();
        ctx.emitter.emitWithLocation(bytecode::OpCode::FINALLY,
                                     static_cast<uint64_t>(ctx.loopManager.getCurrentStackScopeDepth()), block);
        locals.thrown.keep();
        exits.clear(entry.resultSlot, block);
        pushExit(TryExit::THROWN, block);
        locals.exit.keep();

        for (const size_t jump : entry.jumps)
        {
            ctx.emitter.patchJump(jump);
        }
        compileInScope(block);

        compileExit(TryExit::THROWN, locals, block);
        for (const TryExit exit : entry.exits)
        {
            if (exit != TryExit::NEXT)
            {
                compileExit(exit, locals, block);
            }
        }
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
