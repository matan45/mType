#pragma once

#include <cassert>
#include <cstddef>
#include <memory>
#include <utility>
#include "JitContext.hpp"

namespace vm::jit
{
    // The arguments of a call while it runs; the slots are emptied when it
    // ends. They are operand slots of the caller, and the first of them is
    // where an object that is created goes. So a helper stores such a result
    // with replaceWith() only: one stored earlier would be emptied with them.
    class JitCallArguments
    {
    public:
        JitCallArguments(JitContext* context, std::size_t slotCount) : slots(context->callArgs), count(slotCount) {}
        ~JitCallArguments() { release(); }
        JitCallArguments(const JitCallArguments&) = delete;
        JitCallArguments& operator=(const JitCallArguments&) = delete;

        void replaceWith(value::Value* dest, value::Value&& result)
        {
            assert(count == 0 || dest == slots);
            release();
            *dest = std::move(result);
        }

    private:
        void release()
        {
            for (std::size_t i = 0; i < count; ++i)
            {
                // An assignment goes through a temporary that is written in
                // parts and read as a whole: every argument of every call
                // would wait for that.
                std::destroy_at(slots + i);
                std::construct_at(slots + i);
            }
            count = 0;
        }

        value::Value* slots;
        std::size_t count;
    };
}
