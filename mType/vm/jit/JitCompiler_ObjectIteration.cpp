#include "JitEmissionState.hpp"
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

    // Iterator-protocol emitters. Each opcode routes to a runtime helper that
    // calls vm->callMethodFromJit with a fixed method name. The helper takes the
    // receiver out of its operand slot and puts the result there.
    //
    // Peek vs pop semantics:
    //   GET_ITERATOR   pops receiver, pushes iterator. Net: replace receiver.
    //   HAS_NEXT/NEXT/CLOSE
    //                  POP receiver (post-MYT-156, matches handle*Next executors).
    //                  Result slot reuses the receiver's position; net stackDepth
    //                  change is 0.
    // A failed method leaves no result; the code stops there (MYT-738).

    bool emitGetIteratorOp(JitEmissionState& s, const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;

        popType(s);
        s.stackDepth--;

        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));
        Gp sourceKind = cc.new_gp64();
        cc.mov(sourceKind, static_cast<int64_t>(instr.inlineOperands[0]));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_iterator_get),
                  FuncSignature::build<void, value::Value*, JitContext*, uint64_t, uint64_t>());
        inv->set_arg(0, dest);
        inv->set_arg(1, s.ctxPtr);
        inv->set_arg(2, ip);
        inv->set_arg(3, sourceKind);

        emitPendingExceptionExit(s);

        s.slotTypes.push_back(SlotType::BOXED);
        s.stackDepth++;
        return true;
    }

    bool emitIteratorHasNextOp(JitEmissionState& s)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;

        popType(s);
        s.stackDepth--;

        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_iterator_has_next),
                  FuncSignature::build<void, value::Value*, JitContext*, uint64_t>());
        inv->set_arg(0, dest);
        inv->set_arg(1, s.ctxPtr);
        inv->set_arg(2, ip);
        emitPendingExceptionExit(s);

        // Unbox the bool into stackBase so JUMP_IF_FALSE / JUMP_IF_TRUE can
        // consume it from the primitive stack.
        Gp unboxAddr = cc.new_gp64();
        cc.lea(unboxAddr, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
        InvokeNode* unbox;
        cc.invoke(Out(unbox), reinterpret_cast<uint64_t>(jit_unbox_int),
                  FuncSignature::build<int64_t, const value::Value*>());
        unbox->set_arg(0, unboxAddr);
        Gp unboxed = cc.new_gp64();
        unbox->set_ret(0, unboxed);
        cc.mov(Mem(s.stackBase, s.stackDepth * 8), unboxed);

        emitValueDestroy(s, s.stackDepth);

        s.slotTypes.push_back(SlotType::BOOL);
        s.stackDepth++;
        return true;
    }

    // next() and close(): the method's boxed result replaces the receiver.
    static void emitIteratorCall(JitEmissionState& s, void (*helper)(value::Value*, JitContext*))
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;

        popType(s);
        s.stackDepth--;

        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(helper),
                  FuncSignature::build<void, value::Value*, JitContext*>());
        inv->set_arg(0, dest);
        inv->set_arg(1, s.ctxPtr);

        emitPendingExceptionExit(s);

        s.slotTypes.push_back(SlotType::BOXED);
        s.stackDepth++;
    }

    bool emitIteratorNextOp(JitEmissionState& s)
    {
        emitIteratorCall(s, jit_iterator_next);
        return true;
    }

    bool emitIteratorCloseOp(JitEmissionState& s)
    {
        emitIteratorCall(s, jit_iterator_close);
        return true;
    }

    // MYT-631: VALUE_TO_OBJECT rewrites the top of the stack in place, as
    // OBJECT_TO_VALUE does. The slot is typed BOXED afterwards: a value
    // object became an instance, anything else stayed what it was.
    bool emitValueToObjectOp(JitEmissionState& s)
    {
        if (topType(s) == SlotType::OBJECT)
            return true;

        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        Gp addr = cc.new_gp64();
        cc.lea(addr, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 1) * valueSize)));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_value_to_object),
                  FuncSignature::build<void, value::Value*>());
        inv->set_arg(0, addr);
        popType(s);
        s.slotTypes.push_back(SlotType::BOXED);
        return true;
    }

    // OBJECT_TO_VALUE: if TOS is already a VALUE_OBJECT, no-op. Otherwise
    // call jit_object_to_value to convert in place.
    bool emitObjectToValueOp(JitEmissionState& s)
    {
        if (topType(s) == SlotType::VALUE_OBJECT)
            return true;

        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        Gp addr = cc.new_gp64();
        cc.lea(addr, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 1) * valueSize)));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_object_to_value),
                  FuncSignature::build<void, value::Value*>());
        inv->set_arg(0, addr);
        popType(s);
        s.slotTypes.push_back(SlotType::VALUE_OBJECT);
        return true;
    }
}
