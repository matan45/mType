#include "JitCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "JitEmissionState.hpp"
#include "JitHelpers.hpp"
#include <asmjit/x86.h>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    void emitGenericBinop(JitEmissionState& s, uint64_t helperFn,
                          SlotType lType, SlotType rType)
    {
        // MYT-211: the operands are boxed from the stack memory. Flush so the
        // reads see the latest cached values.
        flushAllHints(s);
        auto& cc = s.cc;

        // The result replaces the left operand.
        Gp leftAddr = emitGetBoxedValueAddr(s, s.stackDepth - 1, lType, 0);
        Gp rightAddr = emitGetBoxedValueAddr(s, s.stackDepth, rType, 1);

        // MYT-609: the helper (jit_generic_*) returns a status; an error is
        // the interpreter's, left through the pending-exception exit.
        Gp ipReg = cc.new_gp64();
        cc.mov(ipReg, static_cast<int64_t>(s.currentIP));
        InvokeNode* inv;
        cc.invoke(Out(inv), helperFn,
                  FuncSignature::build<int64_t, value::Value*, const value::Value*, const value::Value*,
                                       JitContext*, uint64_t>());
        inv->set_arg(0, leftAddr);
        inv->set_arg(1, leftAddr);
        inv->set_arg(2, rightAddr);
        inv->set_arg(3, s.ctxPtr);
        inv->set_arg(4, ipReg);
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        emitStatusExit(s, status);
        if (isBoxedSlotType(rType)) emitValueDestroy(s, s.stackDepth);

        // MYT-254: when either operand is string-like or BOXED, the helper
        // (jit_generic_add) may return a STRING value via the string-concat
        // path. emitUnbox via jit_unbox_int would silently return 0 for a
        // STRING, leaving the operand stack with garbage that downstream
        // ops (e.g. NEW String) would treat as the actual concat result.
        // Copy the result Value into boxedBase so the downstream BOXED
        // consumer sees the real concatenated string. Pure numeric mixed
        // cases (e.g. INT+FLOAT) keep the FLOAT/INT unbox path.
        const bool maybeStringConcat =
            lType == SlotType::STRING || rType == SlotType::STRING ||
            isBoxedSlotType(lType)    || isBoxedSlotType(rType);

        if (maybeStringConcat)
        {
            s.slotTypes.push_back(SlotType::BOXED);
        }
        else
        {
            SlotType resType = (lType == SlotType::FLOAT || rType == SlotType::FLOAT)
                             ? SlotType::FLOAT : SlotType::INT;
            emitUnbox(s, leftAddr, s.stackDepth - 1, resType);
            s.slotTypes.push_back(resType);
        }
    }
}
