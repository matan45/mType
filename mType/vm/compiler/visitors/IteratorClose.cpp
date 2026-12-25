#include "IteratorClose.hpp"
#include <cstdint>
#include <vector>
#include "ExitCompiler.hpp"
#include "ExceptionTableWriter.hpp"
#include "../../bytecode/OpCode.hpp"

namespace vm::compiler::visitors
{
    IteratorClose::IteratorClose(CompilerContext& context, size_t slot, ast::ForEachNode* forEach)
        : ctx(context), node(forEach), iteratorSlot(slot), result(context, "$foreach_result", forEach)
    {
    }

    void IteratorClose::enterLoop(size_t loopStart, size_t continueTarget) const
    {
        ctx.loopManager.enterLoop(loopStart, continueTarget);
        ctx.loopManager.currentLoop().returnEntry = {result.getSlot(), {}};
        ctx.exceptionManager.enterTry({loopStart, ctx.loopManager.getCurrentStackScopeDepth(), std::nullopt});
    }

    void IteratorClose::finish(std::optional<size_t> noIterator) const
    {
        const std::vector<size_t> returns = ctx.loopManager.currentLoop().returnEntry->jumps;
        ctx.loopManager.exitLoop();
        const size_t loopEnd = ctx.program.getCurrentOffset();
        const uint32_t level = ctx.exceptionManager.getNestingLevel();
        const size_t loopStart = ctx.exceptionManager.exitTry().beginOffset;

        emitClose();
        if (noIterator)
        {
            ctx.emitter.patchJump(*noIterator);
        }
        const size_t afterLoop = ctx.emitter.emitJump(bytecode::OpCode::JUMP);
        if (!returns.empty())
        {
            for (const size_t jump : returns)
            {
                ctx.emitter.patchJump(jump);
            }
            emitClose();
            result.load();
            ExitCompiler(ctx).leave(control::TryExit::RETURN, node);
        }
        compileThrown(loopStart, loopEnd, level);
        ctx.emitter.patchJump(afterLoop);
    }

    void IteratorClose::compileThrown(size_t loopStart, size_t loopEnd, uint32_t level) const
    {
        const auto scopeDepth = static_cast<uint64_t>(ctx.loopManager.getCurrentStackScopeDepth());
        const size_t thrown = ctx.program.getCurrentOffset();
        ctx.emitter.emitWithLocation(bytecode::OpCode::FINALLY, scopeDepth, node);
        result.keep();
        const size_t close = ctx.program.getCurrentOffset();
        emitClose();
        const size_t closed = ctx.emitter.emitJump(bytecode::OpCode::JUMP);

        // The exception that left the loop goes on, not the one of close().
        const size_t closeFailed = ctx.program.getCurrentOffset();
        ctx.emitter.emitWithLocation(bytecode::OpCode::FINALLY, scopeDepth, node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

        ctx.emitter.patchJump(closed);
        result.load();
        ctx.emitter.emitWithLocation(bytecode::OpCode::RETHROW, node);

        addExceptionHandler(ctx, {loopStart, loopEnd, SIZE_MAX, thrown, "", level});
        addExceptionHandler(ctx, {close, closed, SIZE_MAX, closeFailed, "", level});
    }

    void IteratorClose::emitClose() const
    {
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(iteratorSlot), node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::ITERATOR_CLOSE, node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
    }
}
