#include "JitProfiler.hpp"

namespace vm::jit
{
    JitProfiler::JitProfiler(uint32_t hotThreshold)
        : hotThreshold(hotThreshold)
    {
    }

    bool JitProfiler::recordEntry(uint32_t programId, const std::string& functionName)
    {
        auto it = invocationCounts.find(ProgramFunctionView{programId, functionName});
        if (it == invocationCounts.end())
        {
            it = invocationCounts.emplace(ProgramFunctionKey{programId, functionName}, 0).first;
        }
        const uint32_t count = ++it->second;

        if (count == hotThreshold)
        {
            hotFunctions.push_back(ProgramFunctionKey{programId, functionName});
            return true;
        }

        return false;
    }

    bool JitProfiler::isHot(uint32_t programId, const std::string& functionName) const
    {
        auto it = invocationCounts.find(ProgramFunctionView{programId, functionName});
        return it != invocationCounts.end() && it->second >= hotThreshold;
    }

    uint32_t JitProfiler::getInvocationCount(uint32_t programId, const std::string& functionName) const
    {
        auto it = invocationCounts.find(ProgramFunctionView{programId, functionName});
        return it != invocationCounts.end() ? it->second : 0;
    }

    const std::vector<ProgramFunctionKey>& JitProfiler::getHotFunctions() const
    {
        return hotFunctions;
    }

    void JitProfiler::reset()
    {
        invocationCounts.clear();
        hotFunctions.clear();
    }
}
