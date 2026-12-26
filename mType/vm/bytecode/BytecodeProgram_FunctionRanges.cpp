#include "BytecodeProgram.hpp"
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

// MYT-626: which function an instruction offset belongs to, for passes that
// must not move control flow across a function boundary (jump threading).
//
// The answer used to be worked out by the caller: a scan of every function
// per query, then (MYT-563) a sorted table rebuilt and re-sorted whenever the
// program's length changed, which every shrinking peephole rewrite does.
// The program owns the table now. A rewrite shifts functions without
// reordering them, so the order is computed once and only the extents are
// re-read after an edit.
namespace vm::bytecode
{
    namespace
    {
        std::pair<size_t, size_t> extentOf(const BytecodeProgram::FunctionMetadata* function)
        {
            return {function->startOffset, function->startOffset + function->instructionCount};
        }

        bool startsBefore(const BytecodeProgram::FunctionMetadata* a, const BytecodeProgram::FunctionMetadata* b)
        {
            return extentOf(a) < extentOf(b);
        }
    }

    void BytecodeProgram::invalidateFunctionRanges() const
    {
        functionRangeOwner = nullptr;
        functionRangesStale = true;
    }

    void BytecodeProgram::refreshFunctionRanges() const
    {
        // The pointers are into `functions` of the program that collected
        // them: a copied or moved program collects its own.
        if (functionRangeOwner != this)
        {
            functionsByStart.clear();
            for (const auto& entry : functions)
            {
                const FunctionMetadata& metadata = entry.second;
                // Natives own no instructions (their offsets are placeholders).
                if (metadata.isNative || metadata.instructionCount == 0)
                {
                    continue;
                }
                functionsByStart.push_back(&metadata);
            }
            functionRangeOwner = this;
        }

        // Shifts keep the order; anything else is re-sorted.
        if (!std::is_sorted(functionsByStart.begin(), functionsByStart.end(), startsBefore))
        {
            std::sort(functionsByStart.begin(), functionsByStart.end(), startsBefore);
        }

        functionRanges.resize(functionsByStart.size());
        functionRangeReach.resize(functionsByStart.size());
        size_t reach = 0;
        for (size_t i = 0; i < functionsByStart.size(); ++i)
        {
            functionRanges[i] = extentOf(functionsByStart[i]);
            reach = std::max(reach, functionRanges[i].second);
            functionRangeReach[i] = reach;
        }
        lambdasByCode.clear();
        functionRangesStale = false;
    }

    // The innermost function range holding `offset` (a lambda body may sit
    // inside its enclosing function's range), or -1 for global code.
    //
    // Ranges that start at or before `offset` are tried from the nearest
    // back. functionRangeReach[i] is the farthest end among ranges 0..i: once
    // `offset` is at or past it, no earlier range holds `offset`. Without
    // that stop, an offset in global code walked back over every function
    // of the program (most of the jump-threading time on a large import).
    long long BytecodeProgram::containingFunctionRange(size_t offset) const
    {
        auto it = std::upper_bound(functionRanges.begin(), functionRanges.end(),
                                   std::make_pair(offset, static_cast<size_t>(-1)));
        while (it != functionRanges.begin())
        {
            --it;
            const size_t index = static_cast<size_t>(it - functionRanges.begin());
            if (offset < it->second)
            {
                return static_cast<long long>(index);
            }
            if (offset >= functionRangeReach[index])
            {
                break;
            }
        }
        return -1;
    }

    void BytecodeProgram::requireFunctionRanges() const
    {
        if (functionRangesStale || functionRangeOwner != this)
        {
            refreshFunctionRanges();
        }
    }

    const BytecodeProgram::FunctionMetadata* BytecodeProgram::functionAround(size_t offset) const
    {
        requireFunctionRanges();
        const long long index = containingFunctionRange(offset);
        return index < 0 ? nullptr : functionsByStart[static_cast<size_t>(index)];
    }

    std::vector<std::pair<size_t, size_t>> BytecodeProgram::functionsWithin(size_t start, size_t end) const
    {
        requireFunctionRanges();
        std::vector<std::pair<size_t, size_t>> within;
        for (auto it = std::ranges::lower_bound(functionRanges, std::make_pair(start, size_t{0}));
             it != functionRanges.end() && it->first < end; ++it)
        {
            if (it->second <= end && *it != std::make_pair(start, end)) within.push_back(*it);
        }
        return within;
    }

    const CodeLambdas& BytecodeProgram::lambdasOf(size_t start, size_t end) const
    {
        requireFunctionRanges();
        // The entry is there before its content: findLambdas asks for the bodies
        // of the lambdas, and in a damaged .mtc one may hold its own LAMBDA.
        const auto [entry, isNew] = lambdasByCode.try_emplace({start, end});
        if (isNew)
        {
            entry->second = findLambdas(*this, start, end);
        }
        return entry->second;
    }

    bool BytecodeProgram::inSameFunction(size_t offset1, size_t offset2) const
    {
        requireFunctionRanges();
        // Both in global code (-1), or both in the same innermost function.
        return containingFunctionRange(offset1) == containingFunctionRange(offset2);
    }
}
