#include "JitCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "JitEmissionState.hpp"
#include "JitHelpers.hpp"
#include "../../value/ValueType.hpp"
#include "ic/InlineCacheTable.hpp"
#include "ic/TypeFeedbackCollector.hpp"
#include <asmjit/x86.h>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    namespace
    {
        void emitCheckedUnbox(JitEmissionState& s, int stackIdx, SlotType targetType, uint64_t helper,
                              bool withSide, bool isLeft)
        {
            // Crosses a cc.invoke: flush cached slots first (as emitUnbox does).
            flushAllHints(s);
            auto& cc = s.cc;
            constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
            // Fast path: the Value already has the target's tag; its payload
            // (offset 8, as the inline GET_FIELD reads it) goes straight to
            // stackBase with no call. Anything else takes the helper below.
            const int32_t slotOffset = static_cast<int32_t>(stackIdx * valueSize);
            const auto targetTag = targetType == SlotType::FLOAT ? value::ValueType::FLOAT : value::ValueType::INT;
            Label slow = cc.new_label();
            Label done = cc.new_label();
            Gp tag = cc.new_gp32();
            cc.movzx(tag, byte_ptr(s.boxedBase, slotOffset));
            cc.cmp(tag, static_cast<int32_t>(targetTag));
            cc.jne(slow);
            Gp payload = cc.new_gp64();
            cc.mov(payload, qword_ptr(s.boxedBase, slotOffset + 8));
            cc.mov(qword_ptr(s.stackBase, stackIdx * 8), payload);
            cc.jmp(done);
            cc.bind(slow);
            Gp src = cc.new_gp64();
            cc.lea(src, Mem(s.boxedBase, static_cast<int32_t>(stackIdx * valueSize)));
            Gp out = cc.new_gp64();
            cc.lea(out, Mem(s.stackBase, stackIdx * 8));
            InvokeNode* inv;
            if (withSide)
            {
                Gp ip = cc.new_gp64();
                cc.mov(ip, static_cast<int64_t>(s.currentIP));
                Gp side = cc.new_gp64();
                cc.mov(side, static_cast<int64_t>(isLeft ? 1 : 0));
                cc.invoke(Out(inv), helper,
                          FuncSignature::build<int64_t, const value::Value*, void*, JitContext*, uint64_t, uint64_t>());
                inv->set_arg(0, src);
                inv->set_arg(1, out);
                inv->set_arg(2, s.ctxPtr);
                inv->set_arg(3, ip);
                inv->set_arg(4, side);
            }
            else
            {
                cc.invoke(Out(inv), helper,
                          FuncSignature::build<int64_t, const value::Value*, void*, JitContext*>());
                inv->set_arg(0, src);
                inv->set_arg(1, out);
                inv->set_arg(2, s.ctxPtr);
            }
            Gp status = cc.new_gp64();
            inv->set_ret(0, status);
            emitStatusExit(s, status);
            cc.bind(done);
        }
    }

    void emitArithUnboxed(JitEmissionState& s, int stackIdx, SlotType type, SlotType targetType, bool isLeft)
    {
        if (!s.usesBoxedTypes || !isBoxedSlotType(type)) return;
        const uint64_t helper = targetType == SlotType::FLOAT
            ? reinterpret_cast<uint64_t>(jit_arith_unbox_float)
            : reinterpret_cast<uint64_t>(jit_arith_unbox_int);
        emitCheckedUnbox(s, stackIdx, targetType, helper, /*withSide=*/true, isLeft);
    }

    void emitInvokeUnboxed(JitEmissionState& s, int stackIdx, SlotType type, SlotType targetType,
                           bool isReceiver)
    {
        if (!s.usesBoxedTypes || !isBoxedSlotType(type)) return;
        const uint64_t helper = targetType == SlotType::FLOAT
            ? reinterpret_cast<uint64_t>(jit_invoke_unbox_float)
            : reinterpret_cast<uint64_t>(jit_invoke_unbox_int);
        // The side word says receiver or argument here (MYT-616).
        emitCheckedUnbox(s, stackIdx, targetType, helper, /*withSide=*/true, isReceiver);
    }

    Gp emitOperandPayload(JitEmissionState& s, int stackIdx, SlotType type, SlotType targetType)
    {
        flushAllHints(s);
        auto& cc = s.cc;
        Gp payload = cc.new_gp64();
        if (!s.usesBoxedTypes || !isBoxedSlotType(type))
        {
            cc.mov(payload, Mem(s.stackBase, stackIdx * 8));
            return payload;
        }
        const bool isBool = targetType == SlotType::BOOL;
        const int32_t slotOffset = static_cast<int32_t>(stackIdx * JitEmissionState::VALUE_SIZE);
        Label slow = cc.new_label();
        Label done = cc.new_label();
        Gp tag = cc.new_gp32();
        cc.movzx(tag, byte_ptr(s.boxedBase, slotOffset));
        cc.cmp(tag, static_cast<int32_t>(isBool ? value::ValueType::BOOL : value::ValueType::INT));
        cc.jne(slow);
        // A bool's payload is one byte; the rest of the union is not its.
        if (isBool) cc.movzx(payload.r32(), byte_ptr(s.boxedBase, slotOffset + 8));
        else        cc.mov(payload, qword_ptr(s.boxedBase, slotOffset + 8));
        cc.jmp(done);
        cc.bind(slow);
        Gp addr = cc.new_gp64();
        cc.lea(addr, Mem(s.boxedBase, slotOffset));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_unbox_int),
                  FuncSignature::build<int64_t, const value::Value*>());
        inv->set_arg(0, addr);
        inv->set_ret(0, payload);
        cc.bind(done);
        cc.mov(Mem(s.stackBase, stackIdx * 8), payload);
        return payload;
    }

    void emitInvokeNullCheck(JitEmissionState& s, int stackIdx, SlotType type, bool isReceiver,
                             bool onBoxedStack)
    {
        if (!s.usesBoxedTypes || !(onBoxedStack || isBoxedSlotType(type))) return;
        // The null path crosses a cc.invoke: flush cached slots first.
        flushAllHints(s);
        auto& cc = s.cc;
        const int32_t slotOffset = static_cast<int32_t>(stackIdx * JitEmissionState::VALUE_SIZE);
        Label isNull = cc.new_label();
        Label done = cc.new_label();
        Gp tag = cc.new_gp32();
        cc.movzx(tag, byte_ptr(s.boxedBase, slotOffset));
        cc.cmp(tag, static_cast<int32_t>(value::ValueType::NULL_TYPE));
        cc.je(isNull);
        cc.cmp(tag, static_cast<int32_t>(value::ValueType::VOID));
        cc.jne(done);
        cc.bind(isNull);
        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));
        Gp side = cc.new_gp64();
        cc.mov(side, static_cast<int64_t>(isReceiver ? 1 : 0));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_raise_null_intrinsic_operand),
                  FuncSignature::build<int64_t, JitContext*, uint64_t, uint64_t>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, ip);
        inv->set_arg(2, side);
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        emitStatusExit(s, status);
        cc.bind(done);
    }

    bool isQuickenedSite(const JitEmissionState& s)
    {
        if (!s.typeFeedback) return false;
        auto& table = s.typeFeedback->getICTable();
        return table.hasTypeFeedback(s.program.siteKey(s.currentIP)) && table.getTypeFeedback(s.program.siteKey(s.currentIP)).specialized;
    }
}
