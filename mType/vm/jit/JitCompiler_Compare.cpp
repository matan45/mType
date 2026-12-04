#include "JitCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "JitEmissionState.hpp"
#include "JitHelpers.hpp"
#include "../../value/ValueType.hpp"
#include "../runtime/utils/NumericCompare.hpp"
#include <asmjit/x86.h>

// Comparison opcodes (EQ, NE, LT, GT, LE, GE) in compiled code.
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

        void emitIntCmpRegs(JitEmissionState& s, CmpOp kind, Gp result, Gp left, Gp right)
        {
            auto& cc = s.cc;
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

        // MYT-610: IEEE comparison of two doubles, as the interpreter's
        // orderNumeric / == do. ucomisd sets ZF, PF and CF for an unordered
        // result (a NaN operand), so `<` and `<=` swap the operands and test
        // seta / setae (false when CF is set), `==` also needs PF clear and
        // `!=` is true when PF is set. setb / setbe / sete used to report
        // true for NaN, and setne false.
        void emitFloatCmpRegs(JitEmissionState& s, CmpOp kind, Gp result, Vec left, Vec right)
        {
            auto& cc = s.cc;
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

        // Two operands as Values, by the interpreter's own rules. `==` / `!=`:
        // utils::valuesEqual / valuesNotEqual (MYT-611; `!=` is not the
        // negation of `==` for a bool against an int). Ordering: MYT-606
        // jit_compare_values (boxes unwrapped, int with int or float with
        // float); a non-numeric operand is the interpreter's error, left
        // through the pending-exception exit.
        void emitValuePairCompare(JitEmissionState& s, CmpOp kind, Gp result, Gp leftAddr, Gp rightAddr)
        {
            auto& cc = s.cc;
            InvokeNode* inv;
            if (kind == CmpOp::EQ || kind == CmpOp::NE)
            {
                const uint64_t helper = kind == CmpOp::EQ
                    ? reinterpret_cast<uint64_t>(jit_values_equal)
                    : reinterpret_cast<uint64_t>(jit_values_not_equal);
                cc.invoke(Out(inv), helper,
                          FuncSignature::build<int64_t, const value::Value*, const value::Value*>());
                inv->set_arg(0, leftAddr);
                inv->set_arg(1, rightAddr);
                inv->set_ret(0, result);
                return;
            }
            Gp order = cc.new_gp64();
            cc.mov(order, static_cast<int64_t>(toNumericOrder(kind)));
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

        Gp emitBoxedOperandAddr(JitEmissionState& s, int stackIdx)
        {
            Gp addr = s.cc.new_gp64();
            s.cc.lea(addr, Mem(s.boxedBase,
                static_cast<int32_t>(stackIdx * JitEmissionState::VALUE_SIZE)));
            return addr;
        }

        // Whether a boxed value carrying the primitive's own tag can be
        // compared inline. Two bools have no order: that is the helper's error.
        bool comparesInlineOnSameTag(SlotType primType, CmpOp kind)
        {
            if (primType == SlotType::INT || primType == SlotType::FLOAT) return true;
            return primType == SlotType::BOOL && (kind == CmpOp::EQ || kind == CmpOp::NE);
        }

        value::ValueType tagOf(SlotType primType)
        {
            if (primType == SlotType::FLOAT) return value::ValueType::FLOAT;
            return primType == SlotType::BOOL ? value::ValueType::BOOL : value::ValueType::INT;
        }

        // The boxed Value has the primitive's tag: compare its payload
        // (offset 8, as the inline GET_FIELD reads it) with the raw slot.
        void emitSameTagCompare(JitEmissionState& s, CmpOp kind, Gp result, SlotType primType,
                                int32_t boxedOffset, int primIdx, bool leftBoxed)
        {
            auto& cc = s.cc;
            if (primType == SlotType::FLOAT)
            {
                Vec boxed = cc.new_xmm();
                cc.movsd(boxed, qword_ptr(s.boxedBase, boxedOffset + 8));
                Vec prim = cc.new_xmm();
                cc.movsd(prim, Mem(s.stackBase, primIdx * 8));
                emitFloatCmpRegs(s, kind, result, leftBoxed ? boxed : prim, leftBoxed ? prim : boxed);
                return;
            }
            Gp boxed = cc.new_gp64();
            if (primType == SlotType::BOOL)
                cc.movzx(boxed.r32(), byte_ptr(s.boxedBase, boxedOffset + 8));
            else
                cc.mov(boxed, qword_ptr(s.boxedBase, boxedOffset + 8));
            Gp prim = cc.new_gp64();
            cc.mov(prim, Mem(s.stackBase, primIdx * 8));
            emitIntCmpRegs(s, kind, result, leftBoxed ? boxed : prim, leftBoxed ? prim : boxed);
        }

        // MYT-611: one operand boxed (a field load, a call result), the other
        // a raw primitive slot. Both used to be unboxed to the primitive's
        // type by the permissive helpers, which read any object's first
        // field, turned an int into a float and null into 0, so the JIT
        // answered where the interpreter says "not equal" or fails. Now: the
        // usual case, a boxed value with the primitive's own tag, compares
        // inline; anything else is boxed and compared by the interpreter's
        // rules.
        void emitMixedCompare(JitEmissionState& s, CmpOp kind, Gp result, SlotType lType, SlotType rType)
        {
            auto& cc = s.cc;
            const bool leftBoxed = isBoxedSlotType(lType);
            const int boxedIdx = leftBoxed ? s.stackDepth - 1 : s.stackDepth;
            const int primIdx = leftBoxed ? s.stackDepth : s.stackDepth - 1;
            const SlotType primType = leftBoxed ? rType : lType;
            const int32_t boxedOffset = static_cast<int32_t>(boxedIdx * JitEmissionState::VALUE_SIZE);

            Label slow = cc.new_label();
            Label done = cc.new_label();
            if (comparesInlineOnSameTag(primType, kind))
            {
                Gp tag = cc.new_gp32();
                cc.movzx(tag, byte_ptr(s.boxedBase, boxedOffset));
                cc.cmp(tag, static_cast<int32_t>(tagOf(primType)));
                cc.jne(slow);
                emitSameTagCompare(s, kind, result, primType, boxedOffset, primIdx, leftBoxed);
                cc.jmp(done);
            }
            cc.bind(slow);
            Gp primAddr = cc.new_gp64();
            cc.lea(primAddr, Mem(s.ctxPtr, offsetof(JitContext, callArgs)));
            emitBox(s, primAddr, primIdx, primType);
            Gp boxedAddr = emitBoxedOperandAddr(s, boxedIdx);
            emitValuePairCompare(s, kind, result, leftBoxed ? boxedAddr : primAddr,
                                 leftBoxed ? primAddr : boxedAddr);
            cc.bind(done);
        }

        void emitCmpPrimitive(JitEmissionState& s, CmpOp kind, Gp result,
                              SlotType lType, SlotType rType)
        {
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
                Vec right = consumeXmmHint(s, s.stackDepth);
                Vec left = consumeXmmHint(s, s.stackDepth - 1);
                emitFloatCmpRegs(s, kind, result, left, right);
                return;
            }
            Gp right = consumeGpHint(s, s.stackDepth);
            Gp left = consumeGpHint(s, s.stackDepth - 1);
            emitIntCmpRegs(s, kind, result, left, right);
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

        const bool leftBoxed = isBoxedSlotType(lType);
        const bool rightBoxed = isBoxedSlotType(rType);
        if (leftBoxed || rightBoxed)
        {
            // MYT-211: the boxed paths read memory and call helpers; flush first.
            flushAllHints(s);
            if (leftBoxed && rightBoxed)
            {
                emitValuePairCompare(s, kind, result, emitBoxedOperandAddr(s, s.stackDepth - 1),
                                     emitBoxedOperandAddr(s, s.stackDepth));
            }
            else
            {
                emitMixedCompare(s, kind, result, lType, rType);
            }
            cc.mov(Mem(s.stackBase, (s.stackDepth - 1) * 8), result);
            s.slotTypes.push_back(SlotType::BOOL);
            return;
        }

        emitCmpPrimitive(s, kind, result, lType, rType);
        // MYT-211: write the boolean result via publishGpHint (always writes
        // stackBase). Same final memory state as the original cc.mov.
        s.slotTypes.push_back(SlotType::BOOL);
        publishGpHint(s, s.stackDepth - 1, result);
    }
}
