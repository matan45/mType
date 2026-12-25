#pragma once

#include <asmjit/x86.h>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "../../value/ValueType.hpp"
#include "../bytecode/ExceptionTable.hpp"
#include "../bytecode/BytecodeProgram.hpp"

namespace vm::jit
{
    struct JitContext;
    struct JitEmissionState;

    // Compiled `try`: what a failed instruction does next is decided when it
    // has failed. The instructions that the same entries of the exception table
    // protect share one pad behind the body. It asks jit_enter_handler for the
    // handler and jumps there; without one the code is left as it is outside
    // of a `try`.
    struct JitHandlerPad
    {
        asmjit::Label label;
        size_t instruction = 0;         // one of those that share the pad
        std::vector<size_t> handlers;   // in the compiled range
    };

    class JitHandlerPads
    {
    public:
        JitHandlerPads() = default;
        // The code compiled is [start, end) of the function that `table` is of.
        JitHandlerPads(const bytecode::ExceptionTable& table, size_t start, size_t end);

        // The pad for the instruction being emitted; none when no handler of
        // the compiled code protects it.
        std::optional<asmjit::Label> padFor(JitEmissionState& s);

        // After the body. `leave` is where compiled code stops for an exception.
        void emit(JitEmissionState& s, const asmjit::Label& leave) const;
        bool empty() const { return pads.empty(); }

        // The offsets of the handlers in the compiled range.
        std::vector<size_t> handlerOffsets() const;

    private:
        const bytecode::ExceptionTable* table = nullptr;
        size_t start = 0;
        size_t end = 0;
        // By the entries that cover the instruction.
        std::map<std::vector<size_t>, JitHandlerPad> pads;

        bool isCompiled(size_t offset) const { return offset >= start && offset < end; }
        void emitPad(JitEmissionState& s, const JitHandlerPad& pad, const asmjit::Label& leave) const;
    };

    constexpr uint64_t kNoHandler = UINT64_MAX;

    // The exception that waits in ctx goes to its handler in [0, end): that
    // one's offset, with the exception as the only operand; kNoHandler when the
    // compiled code has none, and then nothing has changed. `inlined` are the
    // locals of a callee whose inlined body may have been left.
    uint64_t jit_enter_handler(JitContext* ctx, const bytecode::ExceptionTable* table, uint64_t instruction,
                               uint64_t end, value::Value* operands, size_t operandCount,
                               value::Value* inlined, size_t inlinedCount);
}
