#pragma once

#include <cstddef>
#include <utility>
#include "JitContext.hpp"

namespace vm::jit
{
    // The arguments of a call while it runs; the slots are emptied when it ends.
    // They belong to the caller's context, so an object passed to one call used
    // to live on until a later call of the same compiled code needed its slot.
    class JitCallArguments
    {
    public:
        JitCallArguments(JitContext* context, std::size_t slotCount) : slots(context->callArgs), count(slotCount) {}
        ~JitCallArguments() { release(); }
        JitCallArguments(const JitCallArguments&) = delete;
        JitCallArguments& operator=(const JitCallArguments&) = delete;

        void replaceWith(value::Value* dest, value::Value&& result)
        {
            release();
            *dest = std::move(result);
        }

    private:
        void release()
        {
            for (std::size_t i = 0; i < count; ++i) slots[i] = std::monostate{};
            count = 0;
        }

        value::Value* slots;
        std::size_t count;
    };
}
