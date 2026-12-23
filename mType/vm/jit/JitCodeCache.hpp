#pragma once
#include <string>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>
#include <memory>
#include "../../value/ValueType.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "JitContext.hpp"
#include <asmjit/x86.h>

namespace vm::jit
{
    // Signature of a JIT-compiled function:
    // Takes a JitContext pointer, returns a Value via the context's stack
    using JitFunction = void(*)(JitContext*);

    // Phase 2: per-index cache entry — pairs the JIT-compiled function
    // pointer with a pre-interned frame-name handle so the nested-dispatch
    // hot path skips both the name hashmap and the per-call internFrameName
    // lookup.
    struct JitIndexedEntry
    {
        JitFunction fn = nullptr;
        bytecode::FunctionNameHandle frameName = bytecode::INVALID_FN_HANDLE;
    };

    /**
     * Stores JIT-compiled native code, keyed by the program that owns the
     * function and the function's name. Two loaded programs may each have a
     * function of one name (MYT-718: a program and a linked library), and
     * function indices are a program's own.
     * Owns the asmjit JitRuntime which manages executable memory pages.
     */
    class JitCodeCache
    {
    public:
        JitCodeCache();
        ~JitCodeCache();

        // Look up a JIT-compiled function. Returns nullptr if not compiled.
        JitFunction lookup(const bytecode::BytecodeProgram* program, const std::string& functionName) const;

        // Phase 2: index-based lookup used by jit_call_function_fast on the
        // CALL_FAST hot path. Returns {nullptr, INVALID_FN_HANDLE} when the
        // slot is not populated; callers fall back to name-based dispatch.
        JitIndexedEntry lookupByIndex(const bytecode::BytecodeProgram* program, size_t funcIndex) const
        {
            const ProgramCode* code = codeOf(program);
            if (!code || funcIndex >= code->byIndex.size()) return {};
            return code->byIndex[funcIndex];
        }

        // Store a compiled function. The code is already added to the JitRuntime.
        void store(const bytecode::BytecodeProgram* program, const std::string& functionName, JitFunction code);

        // Phase 2: populate the index-keyed slot alongside the name-keyed
        // hashmap. frameName should be pre-interned on the owning program
        // (BytecodeProgram::internFrameName). Safe to call with
        // SIZE_MAX / INVALID_FN_HANDLE for OSR-style keys that aren't
        // addressable by function index.
        void storeByIndex(const bytecode::BytecodeProgram* program, size_t funcIndex, JitFunction code,
                          bytecode::FunctionNameHandle frameName);

        // No later lookup finds code of `program`, which is being unloaded: a
        // program loaded afterwards may get its address. The code stays
        // allocated until clear(), as inline caches may still point at it.
        void forgetProgram(const bytecode::BytecodeProgram* program);

        // Invalidate a compiled function (for deoptimization), in every
        // program that has one of this name.
        //
        // MYT-315 contract: any caller MUST also call
        // InlineCacheTable::clearCachedJitForFunction(removed) on every IC
        // table that may hold a reference (today: VirtualMachine::getInlineCacheTable()).
        // Skipping that leaves MethodICEntry.cachedJit slots pointing at code
        // that has already been released, and the JIT direct-call emitter
        // (emitCallMethodOpGeneric) will call into freed memory on the next
        // dispatch. JitCodeCache itself can't do the scrub because it doesn't
        // hold an IC table reference (intentional — keeps the layering one-way:
        // VM -> JitCodeCache, not vice versa).
        //
        // Returns the released JitFunction pointers so the caller can pass
        // them to clearCachedJitForFunction; empty if `functionName` was not
        // in the cache.
        std::vector<JitFunction> invalidate(const std::string& functionName);

        // MYT-316: reverse caller→callee inline edges. When the JIT
        // speculatively pastes plain-function callee G's body into caller F's
        // JIT'd buffer, it calls registerInlineEdge(G, F). If G's body
        // subsequently changes (plugin reload, REPL rebinding), the runtime
        // calls invalidatedInlineCallersOf(G) to get the list of F's that
        // need their JIT'd buffers evicted.
        //
        // The map is keyed by the callee's FunctionNameHandle.id (uint32_t)
        // rather than the handle itself so we don't need to specialize
        // std::hash for FunctionNameHandle.
        //
        // Identity safety: identity is *not* guarded at runtime — the inlined
        // body is statically pasted with no shape/identity check. Safety
        // comes from eager eviction here. Pattern modeled on
        // BytecodeProgram::clearNativeCacheSlots.
        void registerInlineEdge(bytecode::FunctionNameHandle callee,
                                const std::string& caller);
        std::vector<std::string> invalidatedInlineCallersOf(
            bytecode::FunctionNameHandle callee);

        // Check if a function has been compiled
        bool contains(const bytecode::BytecodeProgram* program, const std::string& functionName) const;

        // The same in any program (statistics, which know names only).
        bool contains(const std::string& functionName) const;

        // Get the asmjit runtime for code generation
        asmjit::JitRuntime& getRuntime() { return runtime; }

        // Get number of compiled functions
        size_t size() const;

        // Clear all compiled code
        void clear();

    private:
        struct ProgramCode
        {
            std::unordered_map<std::string, JitFunction> byName;
            std::vector<JitIndexedEntry> byIndex;
        };

        // Few programs are loaded at once, so a scan beats hashing the pointer
        // on the call paths that look code up.
        const ProgramCode* codeOf(const bytecode::BytecodeProgram* program) const
        {
            for (const auto& [owner, code] : programs)
            {
                if (owner == program) return &code;
            }
            return nullptr;
        }
        ProgramCode& codeOrNew(const bytecode::BytecodeProgram* program);

        asmjit::JitRuntime runtime;
        std::vector<std::pair<const bytecode::BytecodeProgram*, ProgramCode>> programs;
        std::vector<JitFunction> forgotten;  // code of unloaded programs

        // MYT-316: callee handle (.id) → list of caller function names that
        // pasted the callee's body inline. Read by invalidatedInlineCallersOf
        // on redefinition; written by registerInlineEdge during JIT emission.
        std::unordered_map<uint32_t, std::vector<std::string>> inlineCallers;
    };
}
