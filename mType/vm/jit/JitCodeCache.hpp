#pragma once
#include <string>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <memory>
#include "../../value/ValueType.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "JitCallSites.hpp"
#include "JitContext.hpp"
#include "JitEntry.hpp"
#include "ProgramFunctionKey.hpp"
#include <asmjit/x86.h>

namespace vm::jit
{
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
     * Stores JIT-compiled native code, keyed by the function's program and
     * name (MYT-719: the programs of a VM share one cache, and code is
     * compiled against its own program's constant pool). `programId` is
     * BytecodeProgram::id().
     * Owns the asmjit JitRuntime which manages executable memory pages.
     */
    class JitCodeCache
    {
    public:
        JitCodeCache();
        ~JitCodeCache();

        // Look up a JIT-compiled function. Returns nullptr if not compiled.
        JitFunction lookup(uint32_t programId, const std::string& functionName) const;

        // Phase 2: index-based lookup used by jit_call_function_fast on the
        // CALL_FAST hot path. Returns {nullptr, INVALID_FN_HANDLE} when the
        // slot is not populated; callers fall back to name-based dispatch.
        JitIndexedEntry lookupByIndex(uint32_t programId, size_t funcIndex) const
        {
            // Calls stay in one program for long stretches: remember its table.
            if (programId != lastIndexedProgram)
            {
                const auto it = byIndex.find(programId);
                if (it == byIndex.end()) return {};
                lastIndexedProgram = programId;
                lastIndexed = &it->second;
            }
            if (funcIndex >= lastIndexed->size()) return {};
            return (*lastIndexed)[funcIndex];
        }

        // Store a compiled function. The code is already added to the JitRuntime.
        void store(uint32_t programId, const std::string& functionName, JitFunction code, JitCallSites sites);

        // MYT-743: the calls `code` makes, for a stack trace; null when it is
        // not one of ours.
        const JitCallSites* callSitesOf(JitFunction code) const;

        // Runs `code` (see JitEntry). Through runCompiled (JitActivation.hpp).
        void enter(JitFunction code, JitContext& context, const void* const*& returnSlot) const
        {
            entry(&context, code, &returnSlot);
        }

        // Phase 2: populate the index-keyed slot alongside the name-keyed
        // hashmap. frameName should be pre-interned on the owning program
        // (BytecodeProgram::internFrameName). Safe to call with
        // SIZE_MAX / INVALID_FN_HANDLE for OSR-style keys that aren't
        // addressable by function index.
        void storeByIndex(uint32_t programId, size_t funcIndex, JitFunction code,
                          bytecode::FunctionNameHandle frameName);

        // Invalidate a compiled function (for deoptimization).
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
        // Returns the released JitFunction pointer so the caller can pass it
        // to clearCachedJitForFunction. Returns nullptr if `functionName` was
        // not in the cache.
        JitFunction invalidate(uint32_t programId, const std::string& functionName);

        // MYT-316: reverse caller→callee inline edges. When the JIT
        // speculatively pastes plain-function callee G's body into caller F's
        // JIT'd buffer, it calls registerInlineEdge(G, F). If G's body
        // subsequently changes (plugin reload, REPL rebinding), the runtime
        // calls invalidatedInlineCallersOf(G) to get the list of F's that
        // need their JIT'd buffers evicted.
        //
        // The map is keyed by the program's id and the callee's
        // FunctionNameHandle.id, an index into that program's names. Only a
        // callee of the caller's own program is inlined, so the callers are
        // names in the same program.
        //
        // Identity safety: identity is *not* guarded at runtime — the inlined
        // body is statically pasted with no shape/identity check. Safety
        // comes from eager eviction here. Pattern modeled on
        // BytecodeProgram::clearNativeCacheSlots.
        void registerInlineEdge(uint32_t programId, bytecode::FunctionNameHandle callee,
                                const std::string& caller);
        std::vector<std::string> invalidatedInlineCallersOf(
            uint32_t programId, bytecode::FunctionNameHandle callee);

        // Check if a function has been compiled
        bool contains(uint32_t programId, const std::string& functionName) const;

        // Get the asmjit runtime for code generation
        asmjit::JitRuntime& getRuntime() { return runtime; }

        // Get number of compiled functions
        size_t size() const { return cache.size(); }

        // Clear all compiled code
        void clear();

        // MYT-719: empties the cache like clear(), but keeps the native code
        // until releaseRetired(), because some of it may be running.
        void retireAll();
        void releaseRetired();

        // A function that creates lambdas has to run with a call frame of its
        // own: they reach its variables through the frame.
        void markNeedsFrame(JitFunction code) { framed.insert(code); }
        bool needsFrame(JitFunction code) const { return !framed.empty() && framed.contains(code); }

    private:
        void release(JitFunction code);

        asmjit::JitRuntime runtime;
        JitEntry entry = nullptr;  // made with the first code
        std::unordered_map<const void*, JitCallSites> callSites;
        std::unordered_set<JitFunction> framed;
        std::unordered_map<ProgramFunctionKey, JitFunction, ProgramFunctionHash, ProgramFunctionEqual> cache;
        std::vector<JitFunction> retired;
        std::unordered_map<uint32_t, std::vector<JitIndexedEntry>> byIndex;
        // The table lookupByIndex used last (program ids start at 1).
        mutable uint32_t lastIndexedProgram = 0;
        mutable const std::vector<JitIndexedEntry>* lastIndexed = nullptr;


        // MYT-316: (program id, callee handle) → caller function names that
        // pasted the callee's body inline. Read by invalidatedInlineCallersOf
        // on redefinition; written by registerInlineEdge during JIT emission.
        std::unordered_map<uint64_t, std::vector<std::string>> inlineCallers;
        static uint64_t inlineKey(uint32_t programId, bytecode::FunctionNameHandle callee)
        {
            return (static_cast<uint64_t>(programId) << 32) | callee.id;
        }
    };
}
