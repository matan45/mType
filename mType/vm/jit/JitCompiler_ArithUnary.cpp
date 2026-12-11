#include "JitCompiler.hpp"
#include <cstdint>
#include <cstring>
#include "JitEmissionState.hpp"
#include "JitHelpers.hpp"
#include "../bytecode/OpCode.hpp"
#include "../runtime/utils/GenericArithmetic.hpp"
#include <asmjit/x86.h>

// MYT-611: NEG, INC and DEC by the operand's slot type, as the interpreter's
// handlers compute them (ArithmeticExecutor::handleNeg / handleInc /
// handleDec): an int wraps, a float stays a float, anything else is an error.
// All three used to be integer instructions on whatever bits the slot held,
// typed INT afterwards, so `-f` on a float returned an int and `f++` in a hot
// loop stopped counting.
namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;
    using OpCode = bytecode::OpCode;

    namespace
    {
        using UnaryOp = runtime::utils::GenericArithmetic::UnaryOp;

        UnaryOp toUnaryOp(OpCode opcode)
        {
            switch (opcode)
            {
                case OpCode::INC: return UnaryOp::Inc;
                case OpCode::DEC: return UnaryOp::Dec;
                default:          return UnaryOp::Neg;
            }
        }

        void emitIntUnary(JitEmissionState& s, OpCode opcode)
        {
            // MYT-211: in-place on TOS — consume into reg, op, publish.
            auto& cc = s.cc;
            Gp value = consumeGpHint(s, s.stackDepth - 1);
            switch (opcode)
            {
                case OpCode::INC: cc.inc(value); break;
                case OpCode::DEC: cc.dec(value); break;
                default:          cc.neg(value); break;
            }
            s.slotTypes.push_back(SlotType::INT);
            publishGpHint(s, s.stackDepth - 1, value);
        }

        Vec emitFloatConstant(JitEmissionState& s, double constant)
        {
            auto& cc = s.cc;
            uint64_t bits;
            std::memcpy(&bits, &constant, sizeof(bits));
            Gp raw = cc.new_gp64();
            cc.mov(raw, static_cast<int64_t>(bits));
            Vec reg = cc.new_xmm();
            cc.movq(reg, raw);
            return reg;
        }

        void emitFloatUnary(JitEmissionState& s, OpCode opcode)
        {
            auto& cc = s.cc;
            Vec value = consumeXmmHint(s, s.stackDepth - 1);
            if (opcode == OpCode::NEG)
            {
                // Flip the sign bit, so -0.0 and NaN negate as IEEE unary minus.
                Gp mask = cc.new_gp64();
                cc.mov(mask, static_cast<int64_t>(0x8000000000000000ULL));
                Vec maskVec = cc.new_xmm();
                cc.movq(maskVec, mask);
                cc.xorpd(value, maskVec);
            }
            else
            {
                Vec one = emitFloatConstant(s, 1.0);
                if (opcode == OpCode::INC)
                    cc.addsd(value, one);
                else
                    cc.subsd(value, one);
            }
            s.slotTypes.push_back(SlotType::FLOAT);
            publishXmmHint(s, s.stackDepth - 1, value, false);
        }

        // A boxed operand (a field load, a call result): its Value's tag is
        // known only at run time, so the shared rule decides, in place.
        void emitBoxedUnary(JitEmissionState& s, OpCode opcode, SlotType type)
        {
            flushAllHints(s);
            auto& cc = s.cc;
            Gp slotAddr = emitGetBoxedValueAddr(s, s.stackDepth - 1, type);
            Gp op = cc.new_gp64();
            cc.mov(op, static_cast<int64_t>(toUnaryOp(opcode)));
            Gp ip = cc.new_gp64();
            cc.mov(ip, static_cast<int64_t>(s.currentIP));
            InvokeNode* inv;
            cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_generic_unary),
                      FuncSignature::build<int64_t, value::Value*, int64_t, JitContext*, uint64_t>());
            inv->set_arg(0, slotAddr);
            inv->set_arg(1, op);
            inv->set_arg(2, s.ctxPtr);
            inv->set_arg(3, ip);
            Gp status = cc.new_gp64();
            inv->set_ret(0, status);
            emitStatusExit(s, status);
            emitMirrorBoxedPayload(s, s.stackDepth - 1);
            s.slotTypes.push_back(SlotType::BOXED);
        }
    }

    bool emitUnaryArithOp(JitEmissionState& s,
                          const bytecode::BytecodeProgram::Instruction& instr)
    {
        const SlotType type = popType(s);
        if (type == SlotType::INT)
        {
            emitIntUnary(s, instr.opcode);
        }
        else if (type == SlotType::FLOAT)
        {
            emitFloatUnary(s, instr.opcode);
        }
        else if (isBoxedSlotType(type))
        {
            emitBoxedUnary(s, instr.opcode, type);
        }
        else
        {
            // A raw bool: the interpreter's "requires numeric value" error.
            s.compileFailed = true;
        }
        return true;
    }
}
