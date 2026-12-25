#pragma once
#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>
#include "../../value/ValueType.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../runtime/utils/NativeStack.hpp"

// Forward declarations
namespace vm::runtime {
    class StackManager;
    class VirtualMachine;
    struct CallFrame;
}

namespace environment {
    class Environment;
}

namespace vm::jit::ic { class InlineCacheTable; }

namespace vm::jit
{
    class JitCodeCache;

    /**
     * Lightweight context passed to JIT-compiled functions.
     * Uses raw pointers to avoid shared_ptr overhead in the hot path.
     * The VM ensures these pointers remain valid for the lifetime of JIT execution.
     */
    struct JitContext
    {
        // The arguments this function was called with. They are the callee's:
        // its prologue moves them into its locals.
        value::Value* args;
        size_t argCount;

        value::Value returnValue;
        bool hasReturnValue;

        const vm::bytecode::BytecodeProgram* program;
        vm::runtime::StackManager* stackManager;
        environment::Environment* environment;
        vm::runtime::VirtualMachine* vm;
        vm::jit::JitCodeCache* jitCodeCache;

        // The arguments of the call that is being made, the receiver first:
        // operand slots of the frame that makes it, or its argument area
        // (JitCompiler_CallArguments.cpp).
        value::Value* callArgs = nullptr;

        vm::jit::ic::InlineCacheTable* icTable = nullptr;
        // The class whose code runs: this name or, while it is empty, the
        // class in the name of `callingFunction` (a handle of `program`),
        // which is only read when an access is checked (JitCallerClass).
        std::string callingClassName;
        vm::bytecode::FunctionNameHandle callingFunction = vm::bytecode::INVALID_FN_HANDLE;

        // MYT-251: per-inlined-frame caller-class override. When the JIT
        // inlines `Foo::bar`'s body inside another function's compilation,
        // private/protected field accesses inside that body must be
        // validated against `Foo`, not the outer function's class. The
        // inlined-emit path pushes the callee's owner class at body
        // entry and pops at body exit; the field-access helpers prefer
        // the top-of-stack name (when depth > 0) over `callingClassName`.
        //
        // Layout chosen so the JIT can emit push/pop as a few inline
        // mov/inc/dec instructions rather than via cc.invoke — a
        // function call per inlined body invocation regressed
        // object_alloc_nested.mt and inline_value_object_hot.mt
        // measurably. The depth bound is INLINE_DEPTH_LIMIT (currently
        // 2) plus headroom; overflow at runtime is undefined but not
        // reachable while INLINE_DEPTH_LIMIT stays << capacity.
        // C-string pointers are stable for the lifetime of the process
        // (interned once per class name in a static set shared by every VM;
        // see JitCompiler_ObjectCallInline.cpp::internInlinedClassName).
        static constexpr size_t MAX_INLINED_CLASS_DEPTH = 8;
        const char* inlinedCallingClassNames[MAX_INLINED_CLASS_DEPTH] = {};
        uint64_t inlinedCallingClassDepth = 0;

        // Stack-object scopes of the call frame that were open when the code
        // was entered: it may run in its caller's frame.
        size_t stackScopeBase = 0;

        value::Value* osrLocals = nullptr;
        size_t osrLocalCount = 0;
        value::Value* osrOutputLocals = nullptr;
        size_t osrExitOffset = 0;
        bool osrExited = false;
        // MYT-608: set by an OSR loop that left through its pending-exception
        // exit after writing its current locals to osrOutputLocals, so a
        // catch in the same function sees them (OSRManager_Unwind.cpp).
        // Sits in osrExited's padding: JitContext's layout is unchanged.
        bool osrFaultExit = false;

        // Exception propagation: JIT helpers catch exceptions and store them here
        // so they don't need to unwind through asmjit-generated frames (no SEH).
        // Callers must check and rethrow after JIT code returns.
        std::exception_ptr pendingException = nullptr;

        // MYT-637: the lowest native stack address at which compiled code may
        // start another frame on this thread (nativeStack::jitFloor; 0 never
        // trips). The self-recursive call guard compares the stack against
        // it, so a recursion of large frames falls back to the interpreter
        // before the native stack runs out. Set for the constructing thread.
        std::uintptr_t nativeStackFloor = vm::runtime::utils::nativeStack::jitFloor();

        // The context of a function that compiled code calls with its current
        // call arguments, on the same thread.
        static JitContext calledFrom(const JitContext& caller, const vm::bytecode::BytecodeProgram* program,
                                     vm::bytecode::FunctionNameHandle function, size_t argCount)
        {
            return JitContext{
                .args = caller.callArgs,
                .argCount = argCount,
                .returnValue = {},
                .hasReturnValue = false,
                .program = program,
                .stackManager = caller.stackManager,
                .environment = caller.environment,
                .vm = caller.vm,
                .jitCodeCache = caller.jitCodeCache,
                .icTable = caller.icTable,
                .callingFunction = function,
                .nativeStackFloor = caller.nativeStackFloor,
            };
        }
    };
}
