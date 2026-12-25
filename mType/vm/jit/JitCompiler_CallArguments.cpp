#include "JitEmissionState.hpp"
#include "JitHelpers.hpp"
#include "../../value/ValueShim.hpp"
#include <asmjit/x86.h>
#include <cstddef>
#include <cstdint>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    namespace
    {
        constexpr int32_t PAYLOAD_OFFSET = 8;

        SlotType slotTypeAt(const JitEmissionState& s, int stackIdx)
        {
            const bool known = stackIdx >= 0 && stackIdx < static_cast<int>(s.slotTypes.size());
            return known ? s.slotTypes[static_cast<size_t>(stackIdx)] : SlotType::INT;
        }

        value::ValueType tagOfPrimitive(SlotType type)
        {
            if (type == SlotType::FLOAT) return value::ValueType::FLOAT;
            return type == SlotType::BOOL ? value::ValueType::BOOL : value::ValueType::INT;
        }

        // A primitive operand as a Value in the argument area, which only ever
        // holds primitives: nothing is released, and the area needs no
        // initialisation.
        Mem emitPrimitiveArgument(JitEmissionState& s, size_t index, int stackIdx, SlotType type)
        {
            auto& cc = s.cc;
            const Mem slot = s.frameExtent.argument(index);
            Mem tag = slot;
            tag.set_size(8);
            Mem payload = slot.clone_adjusted(PAYLOAD_OFFSET);
            payload.set_size(8);
            cc.mov(tag, static_cast<int32_t>(tagOfPrimitive(type)));
            if (type == SlotType::FLOAT)
            {
                Vec number = cc.new_xmm();
                cc.movsd(number, Mem(s.stackBase, stackIdx * 8));
                cc.movsd(payload, number);
                return slot;
            }
            Gp bits = cc.new_gp64();
            cc.mov(bits, Mem(s.stackBase, stackIdx * 8));
            if (type == SlotType::BOOL)
            {
                cc.test(bits, bits);
                cc.setne(bits.r8());
                cc.movzx(bits.r32(), bits.r8());
            }
            cc.mov(payload, bits);
            return slot;
        }
    }

    void emitCallArguments(JitEmissionState& s, size_t count)
    {
        flushAllHints(s);
        if (count == 0) return;
        auto& cc = s.cc;
        const int first = s.stackDepth - static_cast<int>(count);
        for (size_t i = 0; i < count; ++i)
        {
            const int stackIdx = first + static_cast<int>(i);
            const SlotType type = slotTypeAt(s, stackIdx);
            if (!s.usesBoxedTypes) emitPrimitiveArgument(s, i, stackIdx, type);
            else if (!isBoxedSlotType(type)) emitBoxInPlace(s, stackIdx, type);
        }
        for (size_t i = 0; i < count; ++i) popType(s);
        s.stackDepth -= static_cast<int>(count);

        Gp address = cc.new_gp64();
        if (s.usesBoxedTypes)
            cc.lea(address, Mem(s.boxedBase, static_cast<int32_t>(first * JitEmissionState::VALUE_SIZE)));
        else
            cc.lea(address, s.frameExtent.argument(0));
        cc.mov(Mem(s.ctxPtr, offsetof(JitContext, callArgs)), address);
    }

    Gp emitGetBoxedValueAddr(JitEmissionState& s, int stackIdx, SlotType type, size_t scratchIndex)
    {
        auto& cc = s.cc;
        Gp address = cc.new_gp64();
        if (!s.usesBoxedTypes)
        {
            flushAllHints(s);
            cc.lea(address, emitPrimitiveArgument(s, scratchIndex, stackIdx, type));
            return address;
        }
        if (!isBoxedSlotType(type)) emitBoxInPlace(s, stackIdx, type);
        cc.lea(address, Mem(s.boxedBase, static_cast<int32_t>(stackIdx * JitEmissionState::VALUE_SIZE)));
        return address;
    }
}
