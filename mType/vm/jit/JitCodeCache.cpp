#include "JitCodeCache.hpp"
#include <cstddef>
#include <cstdint>

namespace vm::jit
{
    JitCodeCache::JitCodeCache()
    {
    }

    JitCodeCache::~JitCodeCache()
    {
        clear();
    }

    JitCodeCache::ProgramCode& JitCodeCache::codeOrNew(const bytecode::BytecodeProgram* program)
    {
        for (auto& [owner, code] : programs)
        {
            if (owner == program) return code;
        }
        return programs.emplace_back(program, ProgramCode{}).second;
    }

    JitFunction JitCodeCache::lookup(const bytecode::BytecodeProgram* program, const std::string& functionName) const
    {
        const ProgramCode* code = codeOf(program);
        if (!code) return nullptr;
        const auto it = code->byName.find(functionName);
        return it != code->byName.end() ? it->second : nullptr;
    }

    void JitCodeCache::store(const bytecode::BytecodeProgram* program, const std::string& functionName,
                             JitFunction code)
    {
        codeOrNew(program).byName[functionName] = code;
    }

    void JitCodeCache::storeByIndex(const bytecode::BytecodeProgram* program, size_t funcIndex, JitFunction code,
                                    bytecode::FunctionNameHandle frameName)
    {
        if (funcIndex == SIZE_MAX) return;
        auto& byIndex = codeOrNew(program).byIndex;
        if (funcIndex >= byIndex.size()) byIndex.resize(funcIndex + 1);
        byIndex[funcIndex] = JitIndexedEntry{code, frameName};
    }

    void JitCodeCache::forgetProgram(const bytecode::BytecodeProgram* program)
    {
        for (auto it = programs.begin(); it != programs.end(); ++it)
        {
            if (it->first != program) continue;
            for (const auto& [name, code] : it->second.byName) forgotten.push_back(code);
            programs.erase(it);
            return;
        }
    }

    std::vector<JitFunction> JitCodeCache::invalidate(const std::string& functionName)
    {
        std::vector<JitFunction> removed;
        for (auto& [owner, code] : programs)
        {
            const auto it = code.byName.find(functionName);
            if (it == code.byName.end()) continue;

            const JitFunction function = it->second;
            // Release the native code memory
            runtime.release(reinterpret_cast<void*>(function));
            code.byName.erase(it);
            removed.push_back(function);

            // Phase 2: also clear any matching index slot so stale pointers
            // aren't served from the fast path. Linear scan — invalidate is
            // only called on deopt, a rare event.
            for (auto& entry : code.byIndex)
            {
                if (entry.fn == function)
                {
                    entry = {};
                    break;
                }
            }
        }

        // MYT-316: this function may itself have been inlined into other
        // JIT'd callers. Their reverse edges are addressed by a separate
        // invalidatedInlineCallersOf(handle) call from the redefinition
        // path — we don't chain here because we don't have the handle.
        return removed;
    }

    void JitCodeCache::registerInlineEdge(
        bytecode::FunctionNameHandle callee, const std::string& caller)
    {
        if (callee == bytecode::INVALID_FN_HANDLE) return;
        if (caller.empty()) return;
        auto& vec = inlineCallers[callee.id];
        for (const auto& existing : vec)
        {
            if (existing == caller) return;
        }
        vec.push_back(caller);
    }

    std::vector<std::string> JitCodeCache::invalidatedInlineCallersOf(
        bytecode::FunctionNameHandle callee)
    {
        if (callee == bytecode::INVALID_FN_HANDLE) return {};
        auto it = inlineCallers.find(callee.id);
        if (it == inlineCallers.end()) return {};
        std::vector<std::string> result = std::move(it->second);
        inlineCallers.erase(it);
        return result;
    }

    bool JitCodeCache::contains(const bytecode::BytecodeProgram* program, const std::string& functionName) const
    {
        return lookup(program, functionName) != nullptr;
    }

    bool JitCodeCache::contains(const std::string& functionName) const
    {
        for (const auto& [owner, code] : programs)
        {
            if (code.byName.count(functionName) > 0) return true;
        }
        return false;
    }

    size_t JitCodeCache::size() const
    {
        size_t count = 0;
        for (const auto& [owner, code] : programs) count += code.byName.size();
        return count;
    }

    void JitCodeCache::clear()
    {
        for (const auto& [owner, code] : programs)
        {
            for (const auto& [name, function] : code.byName)
            {
                runtime.release(reinterpret_cast<void*>(function));
            }
        }
        for (const JitFunction function : forgotten) runtime.release(reinterpret_cast<void*>(function));
        programs.clear();
        forgotten.clear();
    }
}
