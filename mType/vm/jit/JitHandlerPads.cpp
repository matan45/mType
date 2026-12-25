#include "JitHandlerPads.hpp"

#include <algorithm>
#include "JitCompiler_Joins.hpp"
#include "JitEmissionState.hpp"

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;

    namespace
    {
        size_t handlerOf(const bytecode::ExceptionTableEntry& entry)
        {
            return entry.hasCatchHandler() ? entry.catchIP : entry.finallyIP;
        }

        // The bytecode of the compiled function that is being emitted: the
        // call, for the body of an inlined callee.
        size_t instructionOf(const JitEmissionState& s)
        {
            return s.inlineStack.empty() ? s.currentIP : s.inlineStack.front().callIP;
        }
    }

    JitHandlerPads::JitHandlerPads(const bytecode::ExceptionTable& table, size_t start, size_t end)
        : table(&table), start(start), end(end)
    {
    }

    std::vector<size_t> JitHandlerPads::handlerOffsets() const
    {
        std::vector<size_t> offsets;
        if (!table) return offsets;
        for (const auto& entry : table->getEntries())
        {
            if (isCompiled(handlerOf(entry))) offsets.push_back(handlerOf(entry));
        }
        return offsets;
    }

    std::optional<Label> JitHandlerPads::padFor(JitEmissionState& s)
    {
        if (!table || table->getEntries().empty()) return std::nullopt;
        const size_t instruction = instructionOf(s);
        std::vector<size_t> covering;
        std::vector<size_t> handlers;
        const auto& entries = table->getEntries();
        for (size_t i = 0; i < entries.size(); ++i)
        {
            if (!entries[i].covers(instruction)) continue;
            covering.push_back(i);
            const size_t handler = handlerOf(entries[i]);
            if (isCompiled(handler) && std::ranges::find(handlers, handler) == handlers.end())
                handlers.push_back(handler);
        }
        if (handlers.empty()) return std::nullopt;
        // Handlers come after what they protect; another order has no join.
        if (std::ranges::min(handlers) <= instruction) s.compileFailed = true;

        for (const size_t handler : handlers) noteHandlerEntry(s, handler);
        const auto [it, isNew] = pads.try_emplace(std::move(covering));
        if (isNew) it->second = {s.cc.new_label(), instruction, std::move(handlers)};
        return it->second.label;
    }

    void JitHandlerPads::emit(JitEmissionState& s, const Label& leave) const
    {
        for (const auto& [covering, pad] : pads) emitPad(s, pad, leave);
    }

    void JitHandlerPads::emitPad(JitEmissionState& s, const JitHandlerPad& pad, const Label& leave) const
    {
        auto& cc = s.cc;
        cc.bind(pad.label);
        invalidateAllHints(s);

        Gp tableReg = cc.new_gp64();
        cc.mov(tableReg, reinterpret_cast<uint64_t>(table));
        Gp instruction = cc.new_gp64();
        cc.mov(instruction, static_cast<int64_t>(pad.instruction));
        Gp endReg = cc.new_gp64();
        cc.mov(endReg, static_cast<int64_t>(end));
        Gp operandCount = cc.new_gp64();
        s.frameExtent.loadOperandCount(cc, operandCount);
        Gp inlined = cc.new_gp64();
        cc.mov(inlined, s.localsBase);
        cc.add(inlined, static_cast<int32_t>(s.localCount * s.localStride));
        Gp inlinedCount = cc.new_gp64();
        s.frameExtent.loadLocalCount(cc, inlinedCount);
        cc.sub(inlinedCount, static_cast<int32_t>(s.localCount));

        InvokeNode* inv = nullptr;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_enter_handler),
                  FuncSignature::build<uint64_t, JitContext*, const bytecode::ExceptionTable*, uint64_t, uint64_t,
                                       value::Value*, size_t, value::Value*, size_t>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, tableReg);
        inv->set_arg(2, instruction);
        inv->set_arg(3, endReg);
        inv->set_arg(4, s.boxedBase);
        inv->set_arg(5, operandCount);
        inv->set_arg(6, inlined);
        inv->set_arg(7, inlinedCount);
        Gp handler = cc.new_gp64();
        inv->set_ret(0, handler);
        for (const size_t offset : pad.handlers)
        {
            cc.cmp(handler, static_cast<int32_t>(offset));
            cc.je(s.labels.at(offset));
        }
        cc.jmp(leave);
    }
}
