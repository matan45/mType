#pragma once
#include <cstddef>
#include <variant>
#include "JitContext.hpp"

namespace vm::jit
{
    // Empties the argument slots when the call ends. They belong to the
    // caller's context, so an object passed to one call used to live on until
    // a later call of the same compiled code needed its slot.
    class JitCallArguments
    {
    public:
        JitCallArguments(JitContext* context, std::size_t slotCount) : ctx(context), count(slotCount) {}
        ~JitCallArguments()
        {
            for (std::size_t i = 0; i < count; ++i) ctx->callArgs[i] = std::monostate{};
        }
        JitCallArguments(const JitCallArguments&) = delete;
        JitCallArguments& operator=(const JitCallArguments&) = delete;

    private:
        JitContext* ctx;
        std::size_t count;
    };
}
