#include "JitFrameExtent.hpp"
#include "../../value/ValueType.hpp"
#include <algorithm>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    namespace
    {
        uint64_t g_frameEscapes = 0;

        void loadLater(Compiler& cc, const Gp& reg, std::vector<InstNode*>& loads)
        {
            cc.mov(reg, 0);
            loads.push_back(cc.cursor()->as<InstNode>());
        }

        void fillIn(const std::vector<InstNode*>& loads, size_t slots)
        {
            for (InstNode* load : loads) load->set_op(1, Imm(static_cast<int64_t>(slots)));
        }
    }

    void JitFrameExtent::setLocals(const Mem& area, const Gp& base)
    {
        locals = {area, base, 0};
    }

    void JitFrameExtent::setOperands(const Mem& area, const Gp& base)
    {
        operands = {area, base, 0};
    }

    void JitFrameExtent::setBoxed(const Mem& area, const Gp& base)
    {
        boxed = {area, base, 0};
    }

    void JitFrameExtent::setArguments(const Mem& area)
    {
        arguments = area;
        hasArguments = true;
    }

    Mem JitFrameExtent::argument(size_t index)
    {
        argumentSlots = std::max(argumentSlots, index + 1);
        return arguments.clone_adjusted(static_cast<int64_t>(index * sizeof(value::Value)));
    }

    void JitFrameExtent::loadLocalCount(Compiler& cc, const Gp& reg)
    {
        loadLater(cc, reg, localCounts);
    }

    void JitFrameExtent::loadOperandCount(Compiler& cc, const Gp& reg)
    {
        loadLater(cc, reg, operandCounts);
    }

    void JitFrameExtent::useLocals(size_t end)
    {
        localSlots = std::max(localSlots, end);
    }

    bool JitFrameExtent::finish(Compiler& cc, size_t operandSlots)
    {
        const size_t localCount = std::max<size_t>(localSlots, 1);
        const size_t operandCount = std::max<size_t>(operandSlots, 1);
        fillIn(localCounts, localCount);
        fillIn(operandCounts, operandCount);
        resize(cc, locals, localCount * localStride);
        resize(cc, operands, operandCount * sizeof(int64_t));
        resize(cc, boxed, operandCount * sizeof(value::Value));
        if (hasArguments)
        {
            const size_t bytes = std::max<size_t>(argumentSlots, 1) * sizeof(value::Value);
            cc.set_stack_size(arguments, static_cast<uint32_t>(bytes));
        }
        return staysInside(cc);
    }

    void JitFrameExtent::resize(Compiler& cc, Area& area, size_t bytes)
    {
        if (!area.base.is_valid()) return;
        area.bytes = bytes;
        cc.set_stack_size(area.memory, static_cast<uint32_t>(bytes));
    }

    bool JitFrameExtent::staysInside(const Compiler& cc) const
    {
        for (const BaseNode* node = cc.first_node(); node; node = node->next())
        {
            if (!node->is_inst()) continue;
            const auto accesses = node->as<InstNode>()->operands();
            if (!std::all_of(accesses.begin(), accesses.end(),
                             [this](const Operand_& operand) { return isInside(operand); }))
            {
                return false;
            }
        }
        return true;
    }

    // The emitters name a slot by its displacement from the area's register.
    // An index register is refused: its value is not known here.
    bool JitFrameExtent::isInside(const Operand_& operand) const
    {
        if (!operand.is_mem() || !operand.as<Mem>().has_base_reg()) return true;
        const Mem& access = operand.as<Mem>();
        for (const Area* area : {&locals, &operands, &boxed})
        {
            if (!area->base.is_valid() || access.base_id() != area->base.id()) continue;
            const int64_t offset = access.offset();
            return !access.has_index() && offset >= 0 && static_cast<size_t>(offset) < area->bytes;
        }
        return true;
    }

    bool closeFrame(JitFrameExtent& extent, Compiler& cc, size_t operandSlots)
    {
        if (extent.finish(cc, operandSlots)) return true;
        ++g_frameEscapes;
        return false;
    }

    uint64_t frameEscapeCount()
    {
        return g_frameEscapes;
    }
}
