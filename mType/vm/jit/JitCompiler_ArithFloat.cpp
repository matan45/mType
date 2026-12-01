#include "JitCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "JitEmissionState.hpp"
#include "JitHelpers.hpp"
#include "../bytecode/OpCode.hpp"
#include <asmjit/x86.h>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;
    using OpCode = bytecode::OpCode;

    bool emitFloatArithOps(JitEmissionState& s,
                            const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        if (instr.opcode != OpCode::ADD_FLOAT &&
            instr.opcode != OpCode::SUB_FLOAT &&
            instr.opcode != OpCode::MUL_FLOAT &&
            instr.opcode != OpCode::DIV_FLOAT)
            return false;

        s.stackDepth--;
        SlotType rType = popType(s);
        SlotType lType = popType(s);
        emitEnsureUnboxed(s, s.stackDepth, rType, SlotType::FLOAT);
        emitEnsureUnboxed(s, s.stackDepth - 1, lType, SlotType::FLOAT);
        // MYT-211: reg-reg FLOAT op + publish.
        Vec right = consumeXmmHint(s, s.stackDepth);
        Vec left = consumeXmmHint(s, s.stackDepth - 1);
        if (instr.opcode == OpCode::ADD_FLOAT) cc.addsd(left, right);
        else if (instr.opcode == OpCode::SUB_FLOAT) cc.subsd(left, right);
        else if (instr.opcode == OpCode::MUL_FLOAT) cc.mulsd(left, right);
        else cc.divsd(left, right);
        s.slotTypes.push_back(SlotType::FLOAT);
        publishXmmHint(s, s.stackDepth - 1, left, /*dirty=*/false);
        return true;
    }

    // MYT-606: INT_TO_FLOAT widens the top of stack in place. An INT slot is
    // converted in registers; FLOAT and BOOL slots are unchanged (the
    // interpreter only converts INT); a boxed slot is converted by a helper
    // that leaves non-INT values alone, and keeps its slot type.
    bool emitIntToFloatOp(JitEmissionState& s)
    {
        auto& cc = s.cc;
        const int top = s.stackDepth - 1;
        SlotType vType = popType(s);
        if (vType == SlotType::INT)
        {
            Gp source = consumeGpHint(s, top);
            Vec widened = cc.new_xmm();
            cc.cvtsi2sd(widened, source);
            s.slotTypes.push_back(SlotType::FLOAT);
            publishXmmHint(s, top, widened, /*dirty=*/false);
            return true;
        }
        if (isBoxedSlotType(vType) && s.usesBoxedTypes)
        {
            // The helper reads and writes boxed memory: flush cached slots
            // first, and record no hint after the invoke (MYT-211).
            flushAllHints(s);
            Gp address = cc.new_gp64();
            cc.lea(address, Mem(s.boxedBase,
                static_cast<int32_t>(top * JitEmissionState::VALUE_SIZE)));
            InvokeNode* inv;
            cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_int_to_float_in_place),
                      FuncSignature::build<void, value::Value*>());
            inv->set_arg(0, address);
        }
        s.slotTypes.push_back(vType);
        return true;
    }
}
