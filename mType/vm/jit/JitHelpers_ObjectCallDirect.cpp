#include "JitHelpers.hpp"
#include "JitCallArguments.hpp"
#include "JitCallerClass.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/SignatureUtils.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueShim.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../runtime/utils/UnloadedClass.hpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>
#include <utility>

// Direct JIT->JIT method dispatch (split out of JitHelpers_ObjectCallIC.cpp).
namespace vm::jit
{
    size_t jitProgramIndexOf(const JitContext* ctx, const bytecode::BytecodeProgram* program)
    {
        return ctx->vm->indexOfProgram(program);
    }

    namespace
    {
        using FunctionMetadata = bytecode::BytecodeProgram::FunctionMetadata;

        const std::string& frameNameOf(const FunctionMetadata& function)
        {
            return function.mangledName.empty() ? function.name : function.mangledName;
        }

        vm::runtime::CallFrame methodFrame(const JitContext* ctx,
                                           const bytecode::BytecodeProgram* calleeProgram,
                                           bytecode::FunctionNameHandle frameName,
                                           std::string definingClassName,
                                           size_t argCountPlusReceiver)
        {
            const size_t savedStackSize = ctx->stackManager ? ctx->stackManager->size() : 0;
            vm::runtime::CallFrame frame;
            frame.returnAddress = ctx->vm->getInstructionPointer();
            frame.frameBase = savedStackSize;
            frame.localBase = savedStackSize;
            frame.functionName = frameName;
            frame.definingClassName = std::move(definingClassName);
            frame.programIndex = jitProgramIndexOf(ctx, calleeProgram);
            if (argCountPlusReceiver > 0)
            {
                const value::Value& receiver = ctx->callArgs[0];
                if (value::isObject(receiver))
                    frame.thisInstance = value::asObject(receiver);
                else if (value::isStackObject(receiver))
                    frame.thisInstanceRaw = value::asObjectInstanceRaw(receiver);
            }
            return frame;
        }

        // MYT-745: a compiled loop that goes on after a library was unloaded
        // still names the library's functions.
        void requireLoadedCallee(const JitContext* ctx, const std::string& definingClassName,
                                 const std::string& frameName)
        {
            const value::Value& receiver = ctx->callArgs[0];
            const auto* object = value::isAnyObject(receiver) ? value::asObjectInstanceRaw(receiver) : nullptr;
            if (object && object->getClassDefinitionRaw()->isUnloaded())
            {
                vm::runtime::utils::UnloadedClass::requireLoadedOwner(
                    *object->getClassDefinitionRaw(), definingClassName,
                    runtimeTypes::klass::SignatureUtils::extractSimpleName(frameName), ctx->vm->getEnvironment());
            }
        }

        void initNestedContext(JitContext& nestedCtx, JitContext* ctx,
                               const bytecode::BytecodeProgram* calleeProgram,
                               bytecode::FunctionNameHandle frameName, size_t argCountPlusReceiver)
        {
            nestedCtx.args = ctx->callArgs;
            nestedCtx.argCount = argCountPlusReceiver;
            nestedCtx.hasReturnValue = false;
            nestedCtx.program = calleeProgram;
            nestedCtx.stackManager = ctx->stackManager;
            nestedCtx.environment = ctx->environment;
            nestedCtx.vm = ctx->vm;
            nestedCtx.jitCodeCache = ctx->jitCodeCache;
            nestedCtx.icTable = ctx->icTable;
            nestedCtx.callingFunction = frameName;
        }
    }

    uint32_t jitFrameNameId(const bytecode::BytecodeProgram& program, const void* funcMetadata)
    {
        return program.internFrameName(frameNameOf(*static_cast<const FunctionMetadata*>(funcMetadata))).id;
    }

    // Direct JIT->JIT method dispatch recreates the runtime boundary that
    // callMethodFromJitDirect used to provide. A raw function pointer isn't
    // enough: library callees must run with their owning BytecodeProgram
    // (constant pool, metadata, nested IC lookups) and the VM call stack
    // needs a method frame while the nested JIT body is active so exception
    // handling, access checks, and stack traces see the callee.
    void jit_call_method_direct(JitContext* ctx,
                                 const void* cachedJit,
                                 const bytecode::BytecodeProgram* calleeProgram,
                                 const void* funcMetadata,
                                 size_t argCountPlusReceiver,
                                 uint32_t frameNameId)
    {
        if (ctx->pendingException) return;
        const JitCallArguments released(ctx, argCountPlusReceiver);
        if (!cachedJit || !ctx->vm) return;
        const auto* funcMeta = static_cast<const FunctionMetadata*>(funcMetadata);
        if (!calleeProgram || !funcMeta) return;

        // Mirror tryJitDispatchResolved's native-recursion guard.
        if (ctx->vm->getJitNativeDepth() >= vm::runtime::VirtualMachine::MAX_JIT_NATIVE_DEPTH)
        {
            ctx->pendingException = std::make_exception_ptr(errors::RuntimeException(
                "JIT: native recursion depth exceeded in direct dispatch"));
            return;
        }

        auto fn = reinterpret_cast<void(*)(JitContext*)>(const_cast<void*>(cachedJit));
        const bytecode::FunctionNameHandle frameName{ frameNameId };
        std::string definingClassName = JitCallerClass::ofFunction(frameNameOf(*funcMeta));

        JitContext nestedCtx{};
        initNestedContext(nestedCtx, ctx, calleeProgram, frameName, argCountPlusReceiver);
        if (definingClassName.empty())
            nestedCtx.callingClassName = JitCallerClass::of(*ctx);

        // MYT-611: the frame push is inside the try. At the call-stack limit
        // it throws the stack-overflow error, which used to leave this helper
        // through the calling JIT frame (no unwind data).
        bool framePushed = false;
        ctx->vm->incrementJitNativeDepth();
        try {
            // The running program is loaded, and so are its own functions.
            if (calleeProgram != ctx->program)
                requireLoadedCallee(ctx, definingClassName, frameNameOf(*funcMeta));
            ctx->vm->pushCallFrame(methodFrame(ctx, calleeProgram, frameName, std::move(definingClassName),
                                               argCountPlusReceiver));
            framePushed = true;
            fn(&nestedCtx);
        } catch (...) {
            ctx->pendingException = std::current_exception();
        }
        ctx->vm->decrementJitNativeDepth();
        if (framePushed)
            ctx->vm->popCallStack();

        if (nestedCtx.pendingException && !ctx->pendingException) {
            ctx->pendingException = nestedCtx.pendingException;
            return;
        }
        if (ctx->pendingException) return;

        ctx->returnValue = std::move(nestedCtx.returnValue);
        ctx->hasReturnValue = nestedCtx.hasReturnValue;
    }
}
