#include "JitCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "JitEmissionState.hpp"
#include "JitHelpers.hpp"
#include "../runtime/utils/NumericCompare.hpp"
#include <asmjit/x86.h>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    namespace
    {
        runtime::utils::NumericOrder toNumericOrder(CmpOp kind)
        {
            switch (kind) {
                case CmpOp::LT: return runtime::utils::NumericOrder::LT;
                case CmpOp::GT: return runtime::utils::NumericOrder::GT;
                case CmpOp::LE: return runtime::utils::NumericOrder::LE;
                default:        return runtime::utils::NumericOrder::GE;
            }
        }

        // The boxed operand at `stackIdx`, as a Value*.
        Gp emitBoxedOperandAddr(JitEmissionState& s, int stackIdx)
        {
            Gp addr = s.cc.new_gp64();
            s.cc.lea(addr, Mem(s.boxedBase,
                static_cast<int32_t>(stackIdx * JitEmissionState::VALUE_SIZE)));
            return addr;
        }

        // MYT-606: an ordering comparison of two boxed values (e.g. two field
        // loads), with the interpreter's rules (jit_compare_values). Both
        // sides used to be unboxed as INT, which read a float as 0, so
        // `h.r > g.r` on float fields was always false once compiled. A
        // non-numeric operand leaves through the pending-exception exit.
        void emitBoxedOrderCompare(JitEmissionState& s, CmpOp kind, Gp result)
        {
            auto& cc = s.cc;
            Gp leftAddr = emitBoxedOperandAddr(s, s.stackDepth - 1);
            Gp rightAddr = emitBoxedOperandAddr(s, s.stackDepth);
            Gp order = cc.new_gp64();
            cc.mov(order, static_cast<int64_t>(toNumericOrder(kind)));
            InvokeNode* inv;
            cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_compare_values),
                      FuncSignature::build<int64_t, const value::Value*, const value::Value*,
                                           int64_t, JitContext*>());
            inv->set_arg(0, leftAddr);
            inv->set_arg(1, rightAddr);
            inv->set_arg(2, order);
            inv->set_arg(3, s.ctxPtr);
            inv->set_ret(0, result);
            cc.cmp(result, kJitCompareError);
            cc.je(pendingExceptionExitLabel(s));
        }

        // Returns true if comparison was fully handled (both-boxed).
        // Returns false if types were unboxed and caller should fall through
        // to primitive path.
        bool emitCmpBoxed(JitEmissionState& s, CmpOp kind, Gp result,
                          SlotType& lType, SlotType& rType)
        {
            // MYT-211: boxed-cmp path uses cc.invoke and reads boxed memory;
            // flush before the box reads. No-op when cache is empty.
            flushAllHints(s);
            auto& cc = s.cc;
            bool bothBoxed = isBoxedSlotType(lType) && isBoxedSlotType(rType);

            if (!bothBoxed)
            {
                SlotType target = !isBoxedSlotType(lType) ? lType : rType;
                if (target == SlotType::BOOL) target = SlotType::INT;
                emitEnsureUnboxed(s, s.stackDepth - 1, lType,
                    target == SlotType::FLOAT ? SlotType::FLOAT : SlotType::INT);
                emitEnsureUnboxed(s, s.stackDepth, rType,
                    target == SlotType::FLOAT ? SlotType::FLOAT : SlotType::INT);
                lType = target;
                rType = target;
                return false;
            }

            if (kind == CmpOp::EQ || kind == CmpOp::NE)
            {
                constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;

                Gp leftAddr = cc.new_gp64();
                cc.lea(leftAddr, Mem(s.boxedBase,
                    static_cast<int32_t>((s.stackDepth - 1) * valueSize)));

                Gp rightAddr = cc.new_gp64();
                cc.lea(rightAddr, Mem(s.boxedBase,
                    static_cast<int32_t>(s.stackDepth * valueSize)));

                InvokeNode* inv;
                cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_values_equal),
                          FuncSignature::build<int64_t, const value::Value*,
                                               const value::Value*>());
                inv->set_arg(0, leftAddr);
                inv->set_arg(1, rightAddr);
                inv->set_ret(0, result);

                if (kind == CmpOp::NE)
                    cc.xor_(result, 1);

                return true;
            }

            emitBoxedOrderCompare(s, kind, result);
            return true;
        }

        // MYT-610: IEEE comparison of two FLOAT slots, as the interpreter's
        // orderNumeric / == do. ucomisd sets ZF, PF and CF for an unordered
        // result (a NaN operand), so `<` and `<=` swap the operands and test
        // seta / setae (false when CF is set), `==` also needs PF clear and
        // `!=` is true when PF is set. setb / setbe / sete used to report
        // true for NaN, and setne false.
        void emitFloatCmp(JitEmissionState& s, CmpOp kind, Gp result)
        {
            auto& cc = s.cc;
            Vec right = consumeXmmHint(s, s.stackDepth);
            Vec left = consumeXmmHint(s, s.stackDepth - 1);
            switch (kind)
            {
                case CmpOp::LT: cc.ucomisd(right, left); cc.seta(result.r8()); return;
                case CmpOp::LE: cc.ucomisd(right, left); cc.setae(result.r8()); return;
                case CmpOp::GT: cc.ucomisd(left, right); cc.seta(result.r8()); return;
                case CmpOp::GE: cc.ucomisd(left, right); cc.setae(result.r8()); return;
                case CmpOp::EQ: case CmpOp::NE: break;
            }
            Gp parity = cc.new_gp64();
            cc.ucomisd(left, right);
            if (kind == CmpOp::EQ)
            {
                cc.sete(result.r8());
                cc.setnp(parity.r8());
                cc.and_(result.r8(), parity.r8());
            }
            else
            {
                cc.setne(result.r8());
                cc.setp(parity.r8());
                cc.or_(result.r8(), parity.r8());
            }
        }

        void emitCmpPrimitive(JitEmissionState& s, CmpOp kind, Gp result,
                              SlotType lType, SlotType rType)
        {
            auto& cc = s.cc;

            if (lType == SlotType::FLOAT || rType == SlotType::FLOAT)
            {
                // MYT-609: the compiler widens the int side of a typed mixed
                // comparison (INT_TO_FLOAT), so a raw INT/BOOL slot next to a
                // FLOAT one has no static type. Its bits are not a double and
                // mType does not compare int with float at run time: leave
                // this code to the interpreter, which reports the error.
                if (lType != rType)
                {
                    s.compileFailed = true;
                    return;
                }
                emitFloatCmp(s, kind, result);
            }
            else
            {
                Gp right = consumeGpHint(s, s.stackDepth);
                Gp left = consumeGpHint(s, s.stackDepth - 1);
                cc.cmp(left, right);
                switch (kind) {
                    case CmpOp::EQ: cc.sete(result.r8()); break;
                    case CmpOp::NE: cc.setne(result.r8()); break;
                    case CmpOp::LT: cc.setl(result.r8()); break;
                    case CmpOp::GT: cc.setg(result.r8()); break;
                    case CmpOp::LE: cc.setle(result.r8()); break;
                    case CmpOp::GE: cc.setge(result.r8()); break;
                }
            }
        }
    }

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

    void emitCmp(JitEmissionState& s, CmpOp kind)
    {
        auto& cc = s.cc;
        s.stackDepth--;
        SlotType rType = popType(s);
        SlotType lType = popType(s);

        Gp result = cc.new_gp64();
        cc.xor_(result, result);

        if (isBoxedSlotType(lType) || isBoxedSlotType(rType))
        {
            if (emitCmpBoxed(s, kind, result, lType, rType))
            {
                cc.mov(Mem(s.stackBase, (s.stackDepth - 1) * 8), result);
                s.slotTypes.push_back(SlotType::BOOL);
                return;
            }
        }

        emitCmpPrimitive(s, kind, result, lType, rType);
        // MYT-211: write the boolean result via publishGpHint (always writes
        // stackBase). Same final memory state as the original cc.mov.
        s.slotTypes.push_back(SlotType::BOOL);
        publishGpHint(s, s.stackDepth - 1, result);
    }
}
