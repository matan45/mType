#include "ExitCompiler.hpp"
#include "../../bytecode/OpCode.hpp"

namespace vm::compiler::visitors
{
    using control::TryExit;

    ExitCompiler::ExitCompiler(CompilerContext& context)
        : ctx(context)
    {
    }

    void ExitCompiler::leave(TryExit exit, ast::ASTNode* node) const
    {
        const Target target = targetOf(exit);
        auto* crossed = ctx.exceptionManager.innermostFinallySince(target.offset);
        auto* closing = exit == TryExit::RETURN ? ctx.loopManager.innermostReturnEntry() : nullptr;
        if (closing && (!crossed || closing->loopStart > crossed->beginOffset))
        {
            keepResult(closing->returnEntry->resultSlot, node);
            closeStackScopes(closing->stackScopeDepthAtEntry, node);
            closing->returnEntry->jumps.push_back(ctx.emitter.emitJump(bytecode::OpCode::JUMP));
            return;
        }
        if (!crossed)
        {
            closeStackScopes(target.stackScopeDepth, node);
            finish(exit, node);
            return;
        }
        if (exit == TryExit::RETURN)
        {
            keepResult(crossed->finallyEntry->resultSlot, node);
        }
        // The block may use the objects made before its try.
        closeStackScopes(crossed->stackScopeDepth, node);
        enterFinally(*crossed, exit, node);
    }

    void ExitCompiler::keepResult(size_t slot, ast::ASTNode* node) const
    {
        ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(slot), node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
    }

    void ExitCompiler::enterFinally(control::ExceptionContextManager::TryContext& context, TryExit exit,
                                    ast::ASTNode* node) const
    {
        auto& entry = *context.finallyEntry;
        if (entry.blockHasLoop)
        {
            if (exit != TryExit::RETURN)
            {
                clear(entry.resultSlot, node);
            }
            clear(entry.thrownSlot, node);
        }
        const size_t exitIndex = ctx.program.getConstantPool().addInteger(static_cast<int64_t>(exit));
        ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_INT, static_cast<uint64_t>(exitIndex), node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(entry.exitSlot), node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
        entry.jumps.push_back(ctx.emitter.emitJump(bytecode::OpCode::JUMP));
        entry.exits.insert(exit);
    }

    void ExitCompiler::clear(size_t slot, ast::ASTNode* node) const
    {
        ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(slot), node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
    }

    bool ExitCompiler::breakBindsToLoop() const
    {
        if (!ctx.loopManager.isInLoop()) {
            return false;
        }
        if (!ctx.switchManager.isInSwitch()) {
            return true;
        }
        // Both active: the loop is nested deeper iff it was entered later
        // (strictly larger offset). Equal offsets cannot occur for genuine
        // nesting — compileSwitch emits >= 1 instruction before any case body.
        return ctx.loopManager.getLoopStart()
             > ctx.switchManager.getCurrentSwitchEntryOffset();
    }

    ExitCompiler::Target ExitCompiler::targetOf(TryExit exit) const
    {
        if (exit == TryExit::RETURN)
        {
            return {0, 0};  // the function
        }
        if (exit == TryExit::CONTINUE || breakBindsToLoop())
        {
            return {ctx.loopManager.getLoopStart(), ctx.loopManager.getLoopStackScopeDepth()};
        }
        return {ctx.switchManager.getCurrentSwitchEntryOffset(), ctx.switchManager.getSwitchStackScopeDepth()};
    }

    // MYT-352: a return closes them too, although the frame goes away: in an
    // inlined function there is no frame of its own, and each call left its
    // objects in the caller's. Nothing made in a scope is in use past its end
    // (escape analysis).
    void ExitCompiler::closeStackScopes(uint32_t targetDepth, ast::ASTNode* node) const
    {
        for (uint32_t depth = ctx.loopManager.getCurrentStackScopeDepth(); depth > targetDepth; --depth)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::STACK_SCOPE_LEAVE, node);
        }
    }

    void ExitCompiler::finish(TryExit exit, ast::ASTNode* node) const
    {
        if (exit == TryExit::RETURN)
        {
            if (ctx.functionFrameManager.isInFunction() && ctx.functionFrameManager.currentFrame().isAsync)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::CREATE_PROMISE, node);
            }
            ctx.emitter.emitWithLocation(bytecode::OpCode::RETURN_VALUE, node);
            return;
        }
        const size_t jump = ctx.emitter.emitJump(bytecode::OpCode::JUMP);
        if (exit == TryExit::CONTINUE)
        {
            ctx.loopManager.registerContinue(jump);
        }
        else if (breakBindsToLoop())
        {
            ctx.loopManager.registerBreak(jump);
        }
        else
        {
            ctx.switchManager.registerBreak(jump);
        }
    }
}
