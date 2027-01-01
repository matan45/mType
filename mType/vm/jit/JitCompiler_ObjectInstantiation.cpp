#include "JitEmissionState.hpp"
#include "JitCompiler_Objects.hpp"
#include "JitHelpers.hpp"
#include "../bytecode/OpCode.hpp"
#include <asmjit/x86.h>
#include <cstddef>
#include <cstdint>

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;
    using OpCode = bytecode::OpCode;

    namespace
    {
        // MYT-721: a `new` that names its constructor (third operand).
        void emitNewWithConstructor(JitEmissionState& s, const bytecode::BytecodeProgram::Instruction& instr,
                                    const Gp& dest, const Gp& classIndex, const Gp& argCount)
        {
            auto& cc = s.cc;
            Gp signature = cc.new_gp64();
            cc.mov(signature, static_cast<int64_t>(instr.inlineOperands[2]));
            Gp opcode = cc.new_gp64();
            cc.mov(opcode, static_cast<int64_t>(instr.opcode));
            InvokeNode* inv;
            cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_new_with_constructor),
                      FuncSignature::build<void, value::Value*, JitContext*,
                          uint32_t, size_t, uint32_t, uint32_t>());
            inv->set_arg(0, dest);
            inv->set_arg(1, s.ctxPtr);
            inv->set_arg(2, classIndex);
            inv->set_arg(3, argCount);
            inv->set_arg(4, signature);
            inv->set_arg(5, opcode);
        }
    }

    bool emitNewObjectOp(JitEmissionState& s,
                         const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        uint32_t classIndex = static_cast<uint32_t>(instr.inlineOperands[0]);
        size_t argCount = instr.inlineOperands[1];
        emitCallArguments(s, argCount);
        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
        Gp ciReg = cc.new_gp64();
        cc.mov(ciReg, static_cast<int64_t>(classIndex));
        Gp acReg = cc.new_gp64();
        cc.mov(acReg, static_cast<int64_t>(argCount));
        if (instr.numOperands() > 2)
        {
            emitNewWithConstructor(s, instr, dest, ciReg, acReg);
        }
        else
        {
            InvokeNode* inv;
            const uint64_t helper =
                (instr.opcode == OpCode::NEW_VALUE_OBJECT)
                    ? reinterpret_cast<uint64_t>(jit_new_value_object)
                    : reinterpret_cast<uint64_t>(jit_new_object);
            cc.invoke(Out(inv), helper,
                      FuncSignature::build<void, value::Value*, JitContext*,
                          uint32_t, size_t>());
            inv->set_arg(0, dest);
            inv->set_arg(1, s.ctxPtr);
            inv->set_arg(2, ciReg);
            inv->set_arg(3, acReg);
        }
        emitPendingExceptionExit(s);  // MYT-754: a constructor may throw
        s.slotTypes.push_back(instr.opcode == OpCode::NEW_VALUE_OBJECT
                                  ? SlotType::VALUE_OBJECT
                                  : SlotType::OBJECT);
        s.stackDepth++;
        return true;
    }

    // Dedicated emitter for NEW_STACK. Calls jit_new_stack instead of
    // jit_new_object so the produced Value carries STACK_OBJECT (when the VM
    // hits the trivial-ctor fast path) and avoids the shared_ptr control block
    // + GC register costs.
    bool emitNewStackOp(JitEmissionState& s,
                         const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        uint32_t classIndex = static_cast<uint32_t>(instr.inlineOperands[0]);
        size_t argCount = instr.inlineOperands[1];
        emitCallArguments(s, argCount);
        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
        Gp ciReg = cc.new_gp64();
        cc.mov(ciReg, static_cast<int64_t>(classIndex));
        Gp acReg = cc.new_gp64();
        cc.mov(acReg, static_cast<int64_t>(argCount));
        if (instr.numOperands() > 2)
        {
            emitNewWithConstructor(s, instr, dest, ciReg, acReg);
        }
        else
        {
            InvokeNode* inv;
            cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_new_stack),
                      FuncSignature::build<void, value::Value*, JitContext*,
                          uint32_t, size_t>());
            inv->set_arg(0, dest);
            inv->set_arg(1, s.ctxPtr);
            inv->set_arg(2, ciReg);
            inv->set_arg(3, acReg);
        }
        emitPendingExceptionExit(s);
        s.slotTypes.push_back(SlotType::STACK_OBJECT);
        s.stackDepth++;
        return true;
    }

    // Per-scope NEW_STACK release. Both are single cc.invoke ops — keeps the
    // emit site cheap and lets the runtime helper handle the cold cases
    // (full scope-stack, empty slice, etc.).
    bool emitStackScopeEnterOp(JitEmissionState& s)
    {
        auto& cc = s.cc;
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_stack_scope_enter),
                  FuncSignature::build<void, JitContext*>());
        inv->set_arg(0, s.ctxPtr);
        return true;
    }

    bool emitStackScopeLeaveOp(JitEmissionState& s)
    {
        auto& cc = s.cc;
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_stack_scope_leave),
                  FuncSignature::build<void, JitContext*>());
        inv->set_arg(0, s.ctxPtr);
        return true;
    }

    bool emitCreatePromiseOp(JitEmissionState& s)
    {
        if (!s.usesBoxedTypes || s.stackDepth <= 0)
        {
            s.compileFailed = true;
            return true;
        }

        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        flushAllHints(s);

        const int stackIdx = s.stackDepth - 1;
        SlotType valueType = popType(s);
        Gp valueAddr = cc.new_gp64();
        cc.lea(valueAddr, Mem(s.boxedBase, static_cast<int32_t>(stackIdx * valueSize)));
        emitBoxOrCopy(s, valueAddr, stackIdx, valueType);

        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_create_promise),
                  FuncSignature::build<void, JitContext*, value::Value*>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, valueAddr);

        s.slotTypes.push_back(SlotType::BOXED);
        return true;
    }

    bool emitObjectToValueCreatePromiseOp(JitEmissionState& s)
    {
        if (!s.usesBoxedTypes || s.stackDepth <= 0)
        {
            s.compileFailed = true;
            return true;
        }

        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        flushAllHints(s);

        const int stackIdx = s.stackDepth - 1;
        SlotType valueType = popType(s);
        Gp valueAddr = cc.new_gp64();
        cc.lea(valueAddr, Mem(s.boxedBase, static_cast<int32_t>(stackIdx * valueSize)));
        emitBoxOrCopy(s, valueAddr, stackIdx, valueType);

        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_object_to_value_create_promise),
                  FuncSignature::build<void, JitContext*, value::Value*>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, valueAddr);

        s.slotTypes.push_back(SlotType::BOXED);
        return true;
    }
}
