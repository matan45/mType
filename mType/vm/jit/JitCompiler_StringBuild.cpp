#include "JitEmissionState.hpp"
#include "JitCompiler_Objects.hpp"
#include "JitHelpers.hpp"
#include <asmjit/x86.h>
#include <cstddef>
#include <cstdint>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    // MYT-738: a chain of `+` with a string in it, [a, b, c] -> [text]. The
    // operands are boxed where they lie, so one helper call takes any number
    // of them.
    bool emitStringBuildOp(JitEmissionState& s, const bytecode::BytecodeProgram::Instruction& instr)
    {
        const size_t count = instr.inlineOperands[0];
        if (!s.usesBoxedTypes || count == 0 || count > s.slotTypes.size())
        {
            s.compileFailed = true;
            return true;
        }
        const int first = s.stackDepth - static_cast<int>(count);
        for (int slot = s.stackDepth - 1; slot >= first; --slot)
        {
            const SlotType type = popType(s);
            if (!isBoxedSlotType(type)) emitBoxInPlace(s, slot, type);
        }

        auto& cc = s.cc;
        Gp operands = cc.new_gp64();
        cc.lea(operands, Mem(s.boxedBase, static_cast<int32_t>(first * JitEmissionState::VALUE_SIZE)));
        Gp countReg = cc.new_gp64();
        cc.mov(countReg, static_cast<int64_t>(count));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_string_build),
                  FuncSignature::build<int64_t, value::Value*, uint64_t, JitContext*>());
        inv->set_arg(0, operands);
        inv->set_arg(1, countReg);
        inv->set_arg(2, s.ctxPtr);
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        emitStatusExit(s, status);

        s.slotTypes.push_back(SlotType::STRING);
        s.stackDepth = first + 1;
        return true;
    }
}
