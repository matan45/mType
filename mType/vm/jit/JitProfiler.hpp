#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <cstdint>
#include "ProgramFunctionKey.hpp"

namespace vm::jit
{
    /**
     * Tracks function invocation counts and identifies hot functions, per
     * program (BytecodeProgram::id, MYT-719),
     * for JIT compilation. Activated via PROFILE_ENTER/PROFILE_EXIT opcodes.
     */
    class JitProfiler
    {
    public:
        explicit JitProfiler(uint32_t hotThreshold = 100);

        // Record a function entry — returns true if function just became hot
        bool recordEntry(uint32_t programId, const std::string& functionName);

        // Check if a function has reached the hot threshold
        bool isHot(uint32_t programId, const std::string& functionName) const;

        // Get the invocation count for a function
        uint32_t getInvocationCount(uint32_t programId, const std::string& functionName) const;

        // Get all functions that have been marked as hot
        const std::vector<ProgramFunctionKey>& getHotFunctions() const;

        // Reset profiling data
        void reset();

        // Get/set the hot threshold
        uint32_t getHotThreshold() const { return hotThreshold; }
        void setHotThreshold(uint32_t threshold) { hotThreshold = threshold; }

    private:
        uint32_t hotThreshold;
        std::unordered_map<ProgramFunctionKey, uint32_t, ProgramFunctionHash, ProgramFunctionEqual> invocationCounts;
        std::vector<ProgramFunctionKey> hotFunctions;
    };
}
