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
        // MYT-211: this helper boxes operands via emitBoxOrCopy → cc.invoke,
        // and ends with another cc.invoke to the helper itself. Flush so the
        // box reads see the latest cached values.
        flushAllHints(s);
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;

        Gp leftAddr = cc.new_gp64();
        cc.lea(leftAddr, Mem(s.ctxPtr, offsetof(JitContext, callArgs)));
        emitBoxOrCopy(s, leftAddr, s.stackDepth - 1, lType);

        Gp rightAddr = cc.new_gp64();
        cc.lea(rightAddr, Mem(s.ctxPtr, offsetof(JitContext, callArgs)
                              + static_cast<int32_t>(valueSize)));
        emitBoxOrCopy(s, rightAddr, s.stackDepth, rType);

        Gp resultAddr = cc.new_gp64();
        cc.lea(resultAddr, Mem(s.ctxPtr, offsetof(JitContext, callArgs)
                                + static_cast<int32_t>(2 * valueSize)));

        // MYT-609: the helper (jit_generic_*) returns a status; an error is
        // the interpreter's, left through the pending-exception exit.
        Gp ipReg = cc.new_gp64();
        cc.mov(ipReg, static_cast<int64_t>(s.currentIP));
        InvokeNode* inv;
        cc.invoke(Out(inv), helperFn,
                  FuncSignature::build<int64_t, value::Value*, const value::Value*, const value::Value*,
                                       JitContext*, uint64_t>());
        inv->set_arg(0, resultAddr);
        inv->set_arg(1, leftAddr);
        inv->set_arg(2, rightAddr);
        inv->set_arg(3, s.ctxPtr);
        inv->set_arg(4, ipReg);
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        emitStatusExit(s, status);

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
            Gp destAddr = cc.new_gp64();
            cc.lea(destAddr, Mem(s.boxedBase,
                                 static_cast<int32_t>((s.stackDepth - 1) * valueSize)));
            InvokeNode* cpInv;
            cc.invoke(Out(cpInv), reinterpret_cast<uint64_t>(jit_value_copy),
                      FuncSignature::build<void, value::Value*, const value::Value*>());
            cpInv->set_arg(0, destAddr);
            cpInv->set_arg(1, resultAddr);
            emitMirrorBoxedPayload(s, s.stackDepth - 1);
            s.slotTypes.push_back(SlotType::BOXED);
        }
        else
        {
            SlotType resType = (lType == SlotType::FLOAT || rType == SlotType::FLOAT)
                             ? SlotType::FLOAT : SlotType::INT;
            emitUnbox(s, resultAddr, s.stackDepth - 1, resType);
            s.slotTypes.push_back(resType);
        }
    }
}
