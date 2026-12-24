#include "JitCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "JitCompiler_Joins.hpp"
#include "JitEmissionState.hpp"
#include "JitHelpers.hpp"
#include "../bytecode/OpCode.hpp"
#include <asmjit/x86.h>
#include <cstring>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;
    using OpCode = bytecode::OpCode;

    // The null pushed by the current instruction is never looked at: it is
    // popped at once, or it is the value a void body returns.
    static bool nullIsDiscarded(const JitEmissionState& s)
    {
        const size_t next = s.currentIP + 1;
        if (next >= s.program.getInstructionCount()) return true;
        const OpCode opcode = s.program.getInstruction(next).opcode;
        return opcode == OpCode::POP || (opcode == OpCode::RETURN_VALUE && s.returnsVoid);
    }

    void emitPushNull(JitEmissionState& s)
    {
        auto& cc = s.cc;
        if (s.usesBoxedTypes)
        {
            flushAllHints(s);
            constexpr size_t vs = JitEmissionState::VALUE_SIZE;
            Gp addr = cc.new_gp64();
            cc.lea(addr, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * vs)));
            InvokeNode* inv;
            cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_box_null),
                      FuncSignature::build<void, value::Value*>());
            inv->set_arg(0, addr);
            s.slotTypes.push_back(SlotType::BOXED);
        }
        else if (!nullIsDiscarded(s))
        {
            requestBoxedMode(s);
            return;
        }
        else
        {
            cc.mov(qword_ptr(s.stackBase, s.stackDepth * 8), 0);
            s.slotTypes.push_back(SlotType::INT);
            publishConstHint(s, s.stackDepth, 0);
        }
        s.stackDepth++;
    }

    static bool emitPushOps(JitEmissionState& s,
                             const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        switch (instr.opcode)
        {
            case OpCode::PUSH_INT:
            {
                if (instr.inlineOperands[0] >= s.program.getConstantPool().integers.size())
                { s.compileFailed = true; return true; }
                int64_t val = s.program.getConstantPool().getInteger(instr.inlineOperands[0]);
                // MYT-211: publish a constant hint so downstream consumers
                // (cc.cmp imm, imm-folded shifts, etc.) can fold the literal
                // without going through memory. We still write the value to
                // memory so non-hint-aware consumers stay correct.
                Gp tmp = cc.new_gp64();
                cc.mov(tmp, val);
                cc.mov(Mem(s.stackBase, s.stackDepth * 8), tmp);
                s.slotTypes.push_back(SlotType::INT);
                publishConstHint(s, s.stackDepth, val);
                s.stackDepth++;
                return true;
            }
            case OpCode::PUSH_FLOAT:
            {
                if (instr.inlineOperands[0] >= s.program.getConstantPool().floats.size())
                { s.compileFailed = true; return true; }
                double dval = s.program.getConstantPool().getFloat(instr.inlineOperands[0]);
                uint64_t bits;
                std::memcpy(&bits, &dval, sizeof(bits));
                Gp tmp = cc.new_gp64();
                cc.mov(tmp, static_cast<int64_t>(bits));
                cc.mov(Mem(s.stackBase, s.stackDepth * 8), tmp);
                s.slotTypes.push_back(SlotType::FLOAT);
                // MYT-611: memory only; the slot's hint must not outlive it.
                clearSlotHint(s, s.stackDepth);
                s.stackDepth++;
                return true;
            }
            case OpCode::PUSH_BOOL:
            {
                int64_t val = (instr.inlineOperands[0] != 0) ? 1 : 0;
                Gp tmp = cc.new_gp64();
                cc.mov(tmp, val);
                cc.mov(Mem(s.stackBase, s.stackDepth * 8), tmp);
                s.slotTypes.push_back(SlotType::BOOL);
                publishConstHint(s, s.stackDepth, val);
                s.stackDepth++;
                return true;
            }
            case OpCode::PUSH_NULL:
                emitPushNull(s);
                return true;
            default: return false;
        }
    }

    static bool emitDupOp(JitEmissionState& s)
    {
        // MYT-211: DUP isn't on the hot benchmark path. Flushing keeps the
        // existing memory-based logic exact and correct for any prior hint.
        flushAllHints(s);
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        SlotType tt = topType(s);
        if (s.usesBoxedTypes && isBoxedSlotType(tt))
        {
            Gp src = cc.new_gp64();
            cc.lea(src, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 1) * valueSize)));
            Gp dst = cc.new_gp64();
            cc.lea(dst, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
            InvokeNode* inv;
            cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_value_copy),
                      FuncSignature::build<void, value::Value*, const value::Value*>());
            inv->set_arg(0, dst);
            inv->set_arg(1, src);
        }
        else
        {
            Gp tmp = cc.new_gp64();
            cc.mov(tmp, Mem(s.stackBase, (s.stackDepth - 1) * 8));
            cc.mov(Mem(s.stackBase, s.stackDepth * 8), tmp);
        }
        s.slotTypes.push_back(tt);
        s.stackDepth++;
        return true;
    }

    static bool emitSwapOp(JitEmissionState& s)
    {
        // MYT-211: SWAP isn't a hot path; flush for correctness.
        flushAllHints(s);
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        SlotType t1 = s.slotTypes.size() >= 1 ? s.slotTypes[s.slotTypes.size() - 1] : SlotType::INT;
        SlotType t2 = s.slotTypes.size() >= 2 ? s.slotTypes[s.slotTypes.size() - 2] : SlotType::INT;
        bool b1 = isBoxedSlotType(t1), b2 = isBoxedSlotType(t2);
        if (s.usesBoxedTypes && (b1 || b2))
        {
            if (b1 && b2)
            {
                Gp addrA = cc.new_gp64();
                cc.lea(addrA, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 1) * valueSize)));
                Gp addrB = cc.new_gp64();
                cc.lea(addrB, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 2) * valueSize)));
                InvokeNode* inv;
                cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_value_swap),
                          FuncSignature::build<void, value::Value*, value::Value*>());
                inv->set_arg(0, addrA);
                inv->set_arg(1, addrB);
            }
            else
            {
                s.compileFailed = true;
                return true;
            }
        }
        else
        {
            Gp a = cc.new_gp64();
            Gp b = cc.new_gp64();
            cc.mov(a, Mem(s.stackBase, (s.stackDepth - 1) * 8));
            cc.mov(b, Mem(s.stackBase, (s.stackDepth - 2) * 8));
            cc.mov(Mem(s.stackBase, (s.stackDepth - 1) * 8), b);
            cc.mov(Mem(s.stackBase, (s.stackDepth - 2) * 8), a);
        }
        if (s.slotTypes.size() >= 2)
            std::swap(s.slotTypes[s.slotTypes.size() - 1], s.slotTypes[s.slotTypes.size() - 2]);
        return true;
    }

    bool emitCoreOps(JitEmissionState& s,
                     const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;

        switch (instr.opcode)
        {
            case OpCode::LINE: case OpCode::SOURCE_FILE: case OpCode::NOP:
            case OpCode::LOOP_START: case OpCode::LOOP_END:
            case OpCode::PROFILE_ENTER: case OpCode::PROFILE_EXIT:
            case OpCode::HALT:
                return true;

            case OpCode::PUSH_INT: case OpCode::PUSH_FLOAT:
            case OpCode::PUSH_BOOL: case OpCode::PUSH_NULL:
                return emitPushOps(s, instr);

            case OpCode::POP:
            {
                SlotType pt = popType(s);
                s.stackDepth--;
                // MYT-211: drop the popped slot's hint without flushing — the
                // value is being thrown away. Important: this MUST run after
                // s.stackDepth-- so the hint at the right index is dropped.
                if (!s.usesBoxedTypes && static_cast<size_t>(s.stackDepth) < s.slotHints.size())
                    s.slotHints.resize(static_cast<size_t>(s.stackDepth));
                if (s.usesBoxedTypes && isBoxedSlotType(pt))
                {
                    flushAllHints(s);
                    Gp addr = cc.new_gp64();
                    cc.lea(addr, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
                    InvokeNode* inv;
                    cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_value_destroy),
                              FuncSignature::build<void, value::Value*>());
                    inv->set_arg(0, addr);
                }
                return true;
            }

            case OpCode::DUP:  return emitDupOp(s);
            case OpCode::SWAP: return emitSwapOp(s);

            default:
                return false;
        }
    }
}
