#include "JitCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include "JitEmissionState.hpp"
#include "JitHelpers.hpp"
#include "ic/TypeFeedbackCollector.hpp"
#include "../bytecode/OpCode.hpp"
#include <asmjit/x86.h>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;
    using OpCode = bytecode::OpCode;

    // Defined in JitCompiler_ArithFloat.cpp.
    bool emitFloatArithOps(JitEmissionState& s,
                            const bytecode::BytecodeProgram::Instruction& instr);

    namespace
    {
        bool emitGenericAddSubMul(JitEmissionState& s,
                                   const bytecode::BytecodeProgram::Instruction& instr)
        {
            // MYT-211: generic ADD/SUB/MUL handles the boxed mixed-type path
            // via emitGenericBinop and reads stackBase via Mem(...). Not
            // hint-aware.
            flushAllHints(s);
            auto& cc = s.cc;
            SlotType rType = popType(s), lType = popType(s);
            s.stackDepth--;

            // MYT-609: only two proven ints or two proven floats compute
            // inline. Anything else (a boxed operand, a string, an int meeting a
            // float) runs the interpreter's exact generic op (GenericArithmetic
            // via jit_generic_*): it unboxes boxes, concatenates strings and
            // rejects an int meeting a float. The feedback-guided unbox this
            // used to do read a boxed float as an int (0).
            if (lType == SlotType::INT && rType == SlotType::INT)
            {
                if (instr.opcode == OpCode::MUL)
                {
                    Gp left = cc.new_gp64();
                    Gp right = cc.new_gp64();
                    cc.mov(right, Mem(s.stackBase, s.stackDepth * 8));
                    cc.mov(left, Mem(s.stackBase, (s.stackDepth - 1) * 8));
                    cc.imul(left, right);
                    cc.mov(Mem(s.stackBase, (s.stackDepth - 1) * 8), left);
                }
                else
                {
                    Gp right = cc.new_gp64();
                    cc.mov(right, Mem(s.stackBase, s.stackDepth * 8));
                    if (instr.opcode == OpCode::ADD)
                        cc.add(Mem(s.stackBase, (s.stackDepth - 1) * 8), right);
                    else
                        cc.sub(Mem(s.stackBase, (s.stackDepth - 1) * 8), right);
                }
                s.slotTypes.push_back(SlotType::INT);
            }
            else if (lType == SlotType::FLOAT && rType == SlotType::FLOAT)
            {
                Vec right = cc.new_xmm();
                Vec left = cc.new_xmm();
                cc.movsd(right, Mem(s.stackBase, s.stackDepth * 8));
                cc.movsd(left, Mem(s.stackBase, (s.stackDepth - 1) * 8));
                if (instr.opcode == OpCode::ADD) cc.addsd(left, right);
                else if (instr.opcode == OpCode::SUB) cc.subsd(left, right);
                else cc.mulsd(left, right);
                cc.movsd(Mem(s.stackBase, (s.stackDepth - 1) * 8), left);
                s.slotTypes.push_back(SlotType::FLOAT);
            }
            else
            {
                uint64_t fn;
                if (instr.opcode == OpCode::ADD) fn = (uint64_t)jit_generic_add;
                else if (instr.opcode == OpCode::SUB) fn = (uint64_t)jit_generic_sub;
                else fn = (uint64_t)jit_generic_mul;
                emitGenericBinop(s, fn, lType, rType);
            }
            return true;
        }

        bool emitGenericDivMod(JitEmissionState& s,
                                const bytecode::BytecodeProgram::Instruction& instr)
        {
            // MYT-211: see emitGenericAddSubMul.
            flushAllHints(s);
            auto& cc = s.cc;
            SlotType rType = popType(s), lType = popType(s);
            s.stackDepth--;

            // MYT-609: see emitGenericAddSubMul: proven same-type pairs only.
            if (lType == SlotType::INT && rType == SlotType::INT)
            {
                Gp right = cc.new_gp64();
                cc.mov(right, Mem(s.stackBase, s.stackDepth * 8));
                cc.test(right, right);
                Label nz = cc.new_label();
                cc.jnz(nz);
                emitRuntimeErrorExit(s, instr.opcode == OpCode::DIV
                    ? JitRuntimeError::DivisionByZero : JitRuntimeError::ModuloByZero);
                cc.bind(nz);
                Gp left = cc.new_gp64();
                cc.mov(left, Mem(s.stackBase, (s.stackDepth - 1) * 8));
                Label normalDivMod = cc.new_label();
                Label divModDone = cc.new_label();
                Gp minValue = cc.new_gp64();
                cc.mov(minValue, std::numeric_limits<int64_t>::min());
                cc.cmp(right, -1);
                cc.jne(normalDivMod);
                cc.cmp(left, minValue);
                cc.jne(normalDivMod);
                if (instr.opcode == OpCode::DIV)
                    cc.mov(Mem(s.stackBase, (s.stackDepth - 1) * 8), minValue);
                else
                    cc.mov(qword_ptr(s.stackBase, (s.stackDepth - 1) * 8), 0);
                cc.jmp(divModDone);
                cc.bind(normalDivMod);
                Gp rax = cc.new_gp64();
                Gp rdx = cc.new_gp64();
                cc.mov(rax, left);
                cc.cqo(rdx, rax);
                cc.idiv(rdx, rax, right);
                cc.mov(Mem(s.stackBase, (s.stackDepth - 1) * 8),
                       instr.opcode == OpCode::DIV ? rax : rdx);
                cc.bind(divModDone);
                s.slotTypes.push_back(SlotType::INT);
            }
            else if (lType == SlotType::FLOAT && rType == SlotType::FLOAT
                     && instr.opcode == OpCode::DIV)
            {
                Vec right = cc.new_xmm();
                Vec left = cc.new_xmm();
                cc.movsd(right, Mem(s.stackBase, s.stackDepth * 8));
                cc.movsd(left, Mem(s.stackBase, (s.stackDepth - 1) * 8));
                Vec zero = cc.new_xmm();
                cc.xorpd(zero, zero);
                cc.ucomisd(right, zero);
                Label nz = cc.new_label();
                cc.jp(nz);   // unordered (NaN): skip zero trap
                cc.jne(nz);  // non-zero: skip zero trap
                emitRuntimeErrorExit(s, JitRuntimeError::DivisionByZero);
                cc.bind(nz);
                cc.divsd(left, right);
                cc.movsd(Mem(s.stackBase, (s.stackDepth - 1) * 8), left);
                s.slotTypes.push_back(SlotType::FLOAT);
            }
            else
            {
                uint64_t fn = (instr.opcode == OpCode::DIV)
                    ? (uint64_t)jit_generic_div : (uint64_t)jit_generic_mod;
                emitGenericBinop(s, fn, lType, rType);
            }
            return true;
        }
    }

    bool emitGenericArithmeticOps(JitEmissionState& s,
                                   const bytecode::BytecodeProgram::Instruction& instr)
    {
        switch (instr.opcode)
        {
            case OpCode::ADD_FLOAT: case OpCode::SUB_FLOAT:
            case OpCode::MUL_FLOAT: case OpCode::DIV_FLOAT:
                return emitFloatArithOps(s, instr);
            case OpCode::ADD: case OpCode::SUB: case OpCode::MUL:
                return emitGenericAddSubMul(s, instr);
            case OpCode::DIV: case OpCode::MOD:
                return emitGenericDivMod(s, instr);
            default: return false;
        }
    }
}
