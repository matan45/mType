#include "JitCodeCache.hpp"
#include <cstddef>
#include <cstdint>
#include <utility>

namespace vm::jit
{
    JitCodeCache::JitCodeCache()
    {
    }

    JitCodeCache::~JitCodeCache()
    {
        clear();
    }

    JitFunction JitCodeCache::lookup(uint32_t programId, const std::string& functionName) const
    {
        auto it = cache.find(ProgramFunctionView{programId, functionName});
        return it != cache.end() ? it->second : nullptr;
    }

    void JitCodeCache::store(uint32_t programId, const std::string& functionName, JitFunction code,
                             JitCallSites sites)
    {
        if (!entry) entry = makeJitEntry(runtime);
        cache[ProgramFunctionKey{programId, functionName}] = code;
        callSites[reinterpret_cast<const void*>(code)] = std::move(sites);
    }

    const JitCallSites* JitCodeCache::callSitesOf(JitFunction code) const
    {
        const auto it = callSites.find(reinterpret_cast<const void*>(code));
        return it != callSites.end() ? &it->second : nullptr;
    }

    void JitCodeCache::release(JitFunction code)
    {
        runtime.release(reinterpret_cast<void*>(code));
        callSites.erase(reinterpret_cast<const void*>(code));
        framed.erase(code);  // the address may be used again
    }

    void JitCodeCache::storeByIndex(uint32_t programId, size_t funcIndex, JitFunction code,
                                    bytecode::FunctionNameHandle frameName)
    {
        if (funcIndex == SIZE_MAX) return;
        auto& table = byIndex[programId];
        if (funcIndex >= table.size()) table.resize(funcIndex + 1);
        table[funcIndex] = JitIndexedEntry{code, frameName};
    }

    JitFunction JitCodeCache::invalidate(uint32_t programId, const std::string& functionName)
    {
        auto it = cache.find(ProgramFunctionView{programId, functionName});
        if (it == cache.end()) return nullptr;

        JitFunction removed = it->second;
        release(removed);
        cache.erase(it);

        // Phase 2: also clear any matching index slot so stale pointers
        // aren't served from the fast path. Linear scan — invalidate is
        // only called on deopt, a rare event.
        for (auto& entry : byIndex[programId])
        {
            if (entry.fn == removed)
            {
                entry = {};
                break;
            }
        }

        // MYT-316: this function may itself have been inlined into other
        // JIT'd callers. Their reverse edges are addressed by a separate
        // invalidatedInlineCallersOf(handle) call from the redefinition
        // path — we don't chain here because we don't have the handle.
        return removed;
    }

    void JitCodeCache::registerInlineEdge(
        uint32_t programId, bytecode::FunctionNameHandle callee, const std::string& caller)
    {
        if (callee == bytecode::INVALID_FN_HANDLE) return;
        if (caller.empty()) return;
        auto& vec = inlineCallers[inlineKey(programId, callee)];
        for (const auto& existing : vec)
        {
            if (existing == caller) return;
        }
        vec.push_back(caller);
    }

    std::vector<std::string> JitCodeCache::invalidatedInlineCallersOf(
        uint32_t programId, bytecode::FunctionNameHandle callee)
    {
        if (callee == bytecode::INVALID_FN_HANDLE) return {};
        auto it = inlineCallers.find(inlineKey(programId, callee));
        if (it == inlineCallers.end()) return {};
        std::vector<std::string> result = std::move(it->second);
        inlineCallers.erase(it);
        return result;
    }

    bool JitCodeCache::contains(uint32_t programId, const std::string& functionName) const
    {
        return cache.find(ProgramFunctionView{programId, functionName}) != cache.end();
    }

    void JitCodeCache::clear()
    {
        retireAll();
        releaseRetired();
    }

    void JitCodeCache::retireAll()
    {
        for (const auto& [key, code] : cache)
        {
            retired.push_back(code);
        }
        cache.clear();
        byIndex.clear();
        lastIndexedProgram = 0;
        lastIndexed = nullptr;
        inlineCallers.clear();
    }

    void JitCodeCache::releaseRetired()
    {
        for (const JitFunction code : retired)
        {
            release(code);
        }
        retired.clear();
    }
}
