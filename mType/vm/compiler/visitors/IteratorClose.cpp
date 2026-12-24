#include "IteratorClose.hpp"
#include <cstdint>
#include <vector>
#include "ExitCompiler.hpp"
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
    }

    void IteratorClose::finish(std::optional<size_t> noIterator) const
    {
        const std::vector<size_t> returns = ctx.loopManager.currentLoop().returnEntry->jumps;
        ctx.loopManager.exitLoop();

        emitClose();
        if (noIterator)
        {
            ctx.emitter.patchJump(*noIterator);
        }
        if (returns.empty())
        {
            return;
        }
        const size_t afterLoop = ctx.emitter.emitJump(bytecode::OpCode::JUMP);
        for (const size_t jump : returns)
        {
            ctx.emitter.patchJump(jump);
        }
        emitClose();
        result.load();
        ExitCompiler(ctx).leave(control::TryExit::RETURN, node);
        ctx.emitter.patchJump(afterLoop);
    }

    void IteratorClose::emitClose() const
    {
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(iteratorSlot), node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::ITERATOR_CLOSE, node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
    }
}
