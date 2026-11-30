#include "FunctionCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/functions/ReturnNode.hpp"

// Return emission: the bytecode a `return` produces, including the paths
// through enclosing finally blocks. Return validation and auto-(un)boxing
// stay in FunctionCompiler_Return.cpp.
namespace vm::compiler::visitors
{
    // MYT-352: drain open stack-object scopes before a return transfers control.
    // Mirrors the break/continue precedent (ControlFlowCompiler::compileBreak /
    // compileContinue) so the LEAVE-before-jump invariant holds for *all* control-
    // flow exits, not just loop-exits. Without this, a callee inlined into a hot
    // loop would leak pool slots into the caller's frame on every iteration:
    // inlining elides the callee frame teardown that was the implicit backstop.
    // Safe by the escape-analysis invariant: anything in stackObjects[] at return
    // time has no live references past the innermost open scope.
    void FunctionCompiler::emitStackScopeLeavesBeforeReturn(ast::ASTNode* node)
    {
        const uint32_t depth = ctx.loopManager.getCurrentStackScopeDepth();
        for (uint32_t i = 0; i < depth; ++i)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::STACK_SCOPE_LEAVE, node);
        }
    }

    void FunctionCompiler::emitReturnWithFinally(ast::ReturnNode* node, ast::ASTNode* returnValue)
    {
        // Reuse the same return-value slot across all returns in the same try-finally
        // so the finally block always loads the correct value.
        size_t returnValueSlot = ctx.exceptionManager.getReturnValueSlot();
        if (returnValueSlot == SIZE_MAX)
        {
            returnValueSlot = ctx.variableTracker.getNextLocalSlot();
            ctx.functionFrameManager.updateMaxLocalSlot(returnValueSlot + 1);
            ctx.exceptionManager.setReturnValueSlot(returnValueSlot);
        }

        size_t relativeReturnSlot = returnValueSlot;
        if (ctx.functionFrameManager.isInFunction()) {
            size_t startSlot = ctx.functionFrameManager.currentFrame().localStartSlot;
            relativeReturnSlot = returnValueSlot - startSlot;
        }

        if (returnValue)
        {
            // Async: wrap in Promise before storing so we always store a Promise.
            if (ctx.functionFrameManager.currentFrame().isAsync)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::CREATE_PROMISE, node);
            }

            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(relativeReturnSlot), node);
        }
        else
        {
            // MYT-112: bare `return;` inside a constructor returns `this`, not null.
            if (ctx.functionFrameManager.currentFrame().isConstructor)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, 0u, node);
            }
            else
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
            }

            if (ctx.functionFrameManager.currentFrame().isAsync)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::CREATE_PROMISE, node);
            }

            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(relativeReturnSlot), node);
        }

        emitStackScopeLeavesBeforeReturn(node);

        size_t returnJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP);
        ctx.exceptionManager.registerReturnJump(returnJump);
    }

    void FunctionCompiler::emitReturnWithOuterFinally(ast::ReturnNode* node, ast::ASTNode* returnValue)
    {
        size_t outerReturnValueSlot = ctx.exceptionManager.getReturnValueSlotForOuter();
        if (outerReturnValueSlot == SIZE_MAX)
        {
            outerReturnValueSlot = ctx.variableTracker.getNextLocalSlot();
            ctx.functionFrameManager.updateMaxLocalSlot(outerReturnValueSlot + 1);
            ctx.exceptionManager.setReturnValueSlotForOuter(outerReturnValueSlot);
        }

        size_t relativeOuterReturnSlot = outerReturnValueSlot;
        if (ctx.functionFrameManager.isInFunction()) {
            size_t startSlot = ctx.functionFrameManager.currentFrame().localStartSlot;
            relativeOuterReturnSlot = outerReturnValueSlot - startSlot;
        }

        if (returnValue)
        {
            if (ctx.functionFrameManager.currentFrame().isAsync)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::CREATE_PROMISE, node);
            }
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(relativeOuterReturnSlot),
                                         node);
        }
        else
        {
            // MYT-112: bare `return;` inside a constructor returns `this`.
            if (ctx.functionFrameManager.currentFrame().isConstructor)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, 0u, node);
            }
            else
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
            }

            if (ctx.functionFrameManager.currentFrame().isAsync)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::CREATE_PROMISE, node);
            }

            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(relativeOuterReturnSlot),
                                         node);
        }

        emitStackScopeLeavesBeforeReturn(node);

        size_t returnJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP);
        ctx.exceptionManager.registerReturnJumpWithOuter(returnJump);
    }

    void FunctionCompiler::emitReturnValueBytecode(ast::ReturnNode* node, ast::ASTNode* returnValue)
    {
        // Fallback to ReturnNode when the value's location is missing/invalid.
        ast::ASTNode* locationNode = (returnValue && returnValue->getLocation().getLine() > 0) ? returnValue : node;

        if (returnValue)
        {
            if (ctx.functionFrameManager.currentFrame().isAsync)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::CREATE_PROMISE, locationNode);
            }
            emitStackScopeLeavesBeforeReturn(locationNode);
            ctx.emitter.emitWithLocation(bytecode::OpCode::RETURN_VALUE, locationNode);
        }
        else
        {
            // MYT-112: bare `return;` in a constructor returns `this` (slot 0),
            // mirroring the implicit end-of-body return emitted by MethodCompilerHelper.
            if (ctx.functionFrameManager.currentFrame().isConstructor)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, 0u, node);
                emitStackScopeLeavesBeforeReturn(node);
                ctx.emitter.emitWithLocation(bytecode::OpCode::RETURN_VALUE, node);
            }
            // Async: treat return; as return null wrapped in a Promise so Promise<void>
            // functions can use return; like regular void functions.
            else if (ctx.functionFrameManager.currentFrame().isAsync)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
                ctx.emitter.emitWithLocation(bytecode::OpCode::CREATE_PROMISE, node);
                emitStackScopeLeavesBeforeReturn(node);
                ctx.emitter.emitWithLocation(bytecode::OpCode::RETURN_VALUE, node);
            }
            else
            {
                // Keep stack consistent — every call must leave exactly one value.
                ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
                emitStackScopeLeavesBeforeReturn(node);
                ctx.emitter.emitWithLocation(bytecode::OpCode::RETURN_VALUE, node);
            }
        }
    }
}
