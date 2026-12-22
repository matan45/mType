#include "JitCompiler_Arrays_Internal.hpp"
#include <asmjit/x86.h>
#include <cstddef>
#include <cstdint>
#include "JitHelpers.hpp"
#include "../bytecode/OpCode.hpp"

namespace vm::jit::detail
{
    using namespace asmjit;
    using namespace asmjit::x86;
    using OpCode = bytecode::OpCode;

    static bool emitArrayGetField(JitEmissionState& s,
                                  const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        uint32_t fieldNameIndex = static_cast<uint32_t>(instr.inlineOperands[0]);
        popType(s);
        popType(s);

        Gp idx = cc.new_gp64();
        cc.mov(idx, Mem(s.stackBase, (s.stackDepth - 1) * 8));
        Gp arrAddr = cc.new_gp64();
        cc.lea(arrAddr, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 2) * valueSize)));
        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 2) * valueSize)));
        Gp pPtr = cc.new_gp64();
        cc.mov(pPtr, s.progPtr);
        Gp fnIdx = cc.new_gp64();
        cc.mov(fnIdx, static_cast<int64_t>(fieldNameIndex));
        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));

        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_array_get_field),
                  FuncSignature::build<int64_t, value::Value*, const value::Value*,
                      int64_t, const vm::bytecode::BytecodeProgram*, uint32_t,
                      JitContext*, uint64_t>());
        inv->set_arg(0, dest);
        inv->set_arg(1, arrAddr);
        inv->set_arg(2, idx);
        inv->set_arg(3, pPtr);
        inv->set_arg(4, fnIdx);
        inv->set_arg(5, s.ctxPtr);
        inv->set_arg(6, ip);
        // MYT-608: element field access is bounds-checked too.
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        emitStatusExit(s, status);

        Gp unboxAddr = cc.new_gp64();
        cc.lea(unboxAddr, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 2) * valueSize)));
        InvokeNode* unbox;
        cc.invoke(Out(unbox), reinterpret_cast<uint64_t>(jit_unbox_int),
                  FuncSignature::build<int64_t, const value::Value*>());
        unbox->set_arg(0, unboxAddr);
        Gp unboxed = cc.new_gp64();
        unbox->set_ret(0, unboxed);
        cc.mov(Mem(s.stackBase, (s.stackDepth - 2) * 8), unboxed);

        s.stackDepth -= 2;
        s.slotTypes.push_back(SlotType::BOXED);
        s.stackDepth++;
        return true;
    }

    static bool emitArraySetField(JitEmissionState& s,
                                  const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        uint32_t fieldNameIndex = static_cast<uint32_t>(instr.inlineOperands[0]);
        SlotType valType = popType(s);
        popType(s);
        popType(s);

        Gp newValAddr = emitGetBoxedValueAddr(s, s.stackDepth - 1, valType);

        Gp idx = cc.new_gp64();
        cc.mov(idx, Mem(s.stackBase, (s.stackDepth - 2) * 8));
        Gp arrAddr = cc.new_gp64();
        cc.lea(arrAddr, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 3) * valueSize)));
        Gp pPtr = cc.new_gp64();
        cc.mov(pPtr, s.progPtr);
        Gp fnIdx = cc.new_gp64();
        cc.mov(fnIdx, static_cast<int64_t>(fieldNameIndex));
        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));

        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_array_set_field),
                  FuncSignature::build<int64_t, const value::Value*, int64_t,
                      const value::Value*,
                      const vm::bytecode::BytecodeProgram*, uint32_t,
                      JitContext*, uint64_t>());
        inv->set_arg(0, arrAddr);
        inv->set_arg(1, idx);
        inv->set_arg(2, newValAddr);
        inv->set_arg(3, pPtr);
        inv->set_arg(4, fnIdx);
        inv->set_arg(5, s.ctxPtr);
        inv->set_arg(6, ip);
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        emitStatusExit(s, status);

        if (isBoxedSlotType(valType))
            emitValueDestroy(s, s.stackDepth - 1);
        emitValueDestroy(s, s.stackDepth - 3);

        s.stackDepth -= 3;
        return true;
    }

    // Fused local-array emitter (no copy/destroy overhead). MYT-612: the
    // typed int-array emitters went with their opcodes, which nothing emitted.

    static bool emitArrayLengthLocal(JitEmissionState& s,
                                     const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        size_t localSlot = instr.inlineOperands[0];

        // Read array directly from locals — no jit_value_copy.
        Gp arrAddr = cc.new_gp64();
        cc.lea(arrAddr, Mem(s.localsBase, static_cast<int32_t>(localSlot * s.localStride)));

        Gp dataPtr, arrLen;
        emitExtractArrayInfo(s, static_cast<int>(localSlot + 10000), arrAddr, dataPtr, arrLen);

        // No emitValueDestroy — array stays in locals.
        cc.mov(Mem(s.stackBase, s.stackDepth * 8), arrLen);
        s.slotTypes.push_back(SlotType::INT);
        s.stackDepth++;
        return true;
    }

    bool emitTypedArrayOps(JitEmissionState& s,
                           const bytecode::BytecodeProgram::Instruction& instr)
    {
        switch (instr.opcode)
        {
            case OpCode::ARRAY_GET_FIELD:     return emitArrayGetField(s, instr);
            case OpCode::ARRAY_SET_FIELD:     return emitArraySetField(s, instr);
            case OpCode::ARRAY_LENGTH_LOCAL:  return emitArrayLengthLocal(s, instr);
            default:                          return false;
        }
    }
}
