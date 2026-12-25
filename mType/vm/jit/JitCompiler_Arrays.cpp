#include "JitEmissionState.hpp"
#include "JitCompiler_Arrays_Internal.hpp"
#include <asmjit/x86.h>
#include <cstddef>
#include <cstdint>
#include "JitHelpers.hpp"
#include "../bytecode/OpCode.hpp"

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;
    using OpCode = bytecode::OpCode;

    static bool emitNewArray(JitEmissionState& s,
                             const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        uint32_t typeIndex = static_cast<uint32_t>(instr.inlineOperands[0]);
        Gp sizeVal = emitOperandPayload(s, s.stackDepth - 1, popType(s), SlotType::INT);

        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 1) * valueSize)));
        Gp idx = cc.new_gp64();
        cc.mov(idx, static_cast<int64_t>(typeIndex));
        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));

        InvokeNode* inv;
        const auto helper = instr.numOperands() > 1 ? jit_new_array_typeparam : jit_new_array;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(helper),
                  FuncSignature::build<int64_t, value::Value*, JitContext*,
                      uint32_t, int64_t, uint64_t>());
        inv->set_arg(0, dest);
        inv->set_arg(1, s.ctxPtr);
        inv->set_arg(2, idx);
        inv->set_arg(3, sizeVal);
        inv->set_arg(4, ip);
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        // MYT-608: a negative size raises the interpreter's error.
        emitStatusExit(s, status);

        s.slotTypes.push_back(SlotType::ARRAY);
        return true;
    }

    // MYT-146: NEW_ARRAY_MULTI. Operands: [typeIdx, totalDims, specifiedDims].
    // Dimension sizes are on the operand stack (specifiedDims of them), with
    // dim_0 deepest and dim_last on top. Box each into ctx->callArgs[0..N-1],
    // call helper, push the resulting boxed array as the first dimension-slot's
    // replacement.
    static bool emitNewArrayMulti(JitEmissionState& s,
                                   const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        uint32_t typeIndex      = static_cast<uint32_t>(instr.inlineOperands[0]);
        uint32_t totalDims      = static_cast<uint32_t>(instr.inlineOperands[1]);
        uint32_t specifiedDims  = instr.numOperands() > 2
                                   ? static_cast<uint32_t>(instr.inlineOperands[2])
                                   : totalDims;

        // emitBoxCallArgs takes the top `specifiedDims` slots in order and
        // preserves dim_0-deepest → callArgs[0] semantics.
        emitBoxCallArgs(s, specifiedDims);
        // Pop the size slots; a size may be boxed (the element of a list).
        emitPopAndDestroyArgs(s, specifiedDims);

        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
        Gp typeIdxReg = cc.new_gp64();
        cc.mov(typeIdxReg, static_cast<int64_t>(typeIndex));
        Gp totalDimsReg = cc.new_gp64();
        cc.mov(totalDimsReg, static_cast<int64_t>(totalDims));
        Gp specifiedDimsReg = cc.new_gp64();
        cc.mov(specifiedDimsReg, static_cast<int64_t>(specifiedDims));
        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));

        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_new_array_multi),
                  FuncSignature::build<int64_t, value::Value*, JitContext*,
                      uint32_t, uint32_t, uint32_t, uint64_t>());
        inv->set_arg(0, dest);
        inv->set_arg(1, s.ctxPtr);
        inv->set_arg(2, typeIdxReg);
        inv->set_arg(3, totalDimsReg);
        inv->set_arg(4, specifiedDimsReg);
        inv->set_arg(5, ip);
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        emitStatusExit(s, status);

        s.slotTypes.push_back(SlotType::ARRAY);
        s.stackDepth++;
        return true;
    }

    // MYT-749: raises when the element just read into `slot` is null; its index
    // is still in the slot above. One compare on the way through.
    static void emitUnsetElementCheck(JitEmissionState& s, int slot)
    {
        auto& cc = s.cc;
        Label isSet = cc.new_label();
        cc.cmp(byte_ptr(s.boxedBase, static_cast<int32_t>(slot * JitEmissionState::VALUE_SIZE)),
               static_cast<int32_t>(value::ValueType::NULL_TYPE));
        cc.jne(isSet);
        Gp index = cc.new_gp64();
        cc.mov(index, Mem(s.stackBase, (slot + 1) * 8));
        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_raise_unset_element),
                  FuncSignature::build<int64_t, JitContext*, uint64_t, int64_t>());
        inv->set_arg(0, s.ctxPtr);
        inv->set_arg(1, ip);
        inv->set_arg(2, index);
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        emitStatusExit(s, status);
        cc.bind(isSet);
    }

    static bool emitArrayGet(JitEmissionState& s, const bytecode::BytecodeProgram::Instruction& instr)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        // Leaves the index in its raw slot too, whatever it was read from.
        Gp indexVal = emitOperandPayload(s, s.stackDepth - 1, popType(s), SlotType::INT);
        popType(s);
        Gp arrAddr = cc.new_gp64();
        cc.lea(arrAddr, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 2) * valueSize)));
        Gp dest = cc.new_gp64();
        cc.lea(dest, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 2) * valueSize)));

        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_array_get),
                  FuncSignature::build<int64_t, value::Value*, const value::Value*,
                      int64_t, JitContext*, uint64_t>());
        inv->set_arg(0, dest);
        inv->set_arg(1, arrAddr);
        inv->set_arg(2, indexVal);
        inv->set_arg(3, s.ctxPtr);
        inv->set_arg(4, ip);
        // MYT-608: out-of-bounds / non-array raises the interpreter's error
        // before anything reads the (untouched) result slot.
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        emitStatusExit(s, status);
        if (instr.hasOperands())
        {
            emitUnsetElementCheck(s, s.stackDepth - 2);
        }

        s.stackDepth--;
        s.slotTypes.push_back(SlotType::BOXED);
        return true;
    }

    static bool emitArraySet(JitEmissionState& s)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        SlotType valType = popType(s);
        SlotType indexType = popType(s);
        popType(s);

        Gp valAddr = emitGetBoxedValueAddr(s, s.stackDepth - 1, valType);
        Gp indexVal = emitOperandPayload(s, s.stackDepth - 2, indexType, SlotType::INT);
        Gp arrAddr = cc.new_gp64();
        cc.lea(arrAddr, Mem(s.boxedBase, static_cast<int32_t>((s.stackDepth - 3) * valueSize)));

        Gp ip = cc.new_gp64();
        cc.mov(ip, static_cast<int64_t>(s.currentIP));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_array_set),
                  FuncSignature::build<int64_t, const value::Value*, int64_t,
                      const value::Value*, JitContext*, uint64_t>());
        inv->set_arg(0, arrAddr);
        inv->set_arg(1, indexVal);
        inv->set_arg(2, valAddr);
        inv->set_arg(3, s.ctxPtr);
        inv->set_arg(4, ip);
        Gp status = cc.new_gp64();
        inv->set_ret(0, status);
        emitStatusExit(s, status);

        if (isBoxedSlotType(valType))
            emitValueDestroy(s, s.stackDepth - 1);
        emitValueDestroy(s, s.stackDepth - 3);

        s.stackDepth -= 3;
        return true;
    }

    static bool emitArrayLength(JitEmissionState& s)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        popType(s);

        int arrSlot = s.stackDepth - 1;
        Gp arrAddr = cc.new_gp64();
        cc.lea(arrAddr, Mem(s.boxedBase, static_cast<int32_t>(arrSlot * valueSize)));

        // Operand-stack slots are reused for different arrays inside hot loops,
        // so do not cache by stack position here.
        Gp dataPtr, arrLen;
        detail::emitExtractArrayInfo(s, -1, arrAddr, dataPtr, arrLen);

        emitValueDestroy(s, s.stackDepth - 1);

        cc.mov(Mem(s.stackBase, (s.stackDepth - 1) * 8), arrLen);
        s.slotTypes.push_back(SlotType::INT);
        return true;
    }

    static bool emitBasicArrayOps(JitEmissionState& s,
                                  const bytecode::BytecodeProgram::Instruction& instr)
    {
        switch (instr.opcode)
        {
            case OpCode::NEW_ARRAY:         return emitNewArray(s, instr);
            case OpCode::NEW_ARRAY_MULTI:   return emitNewArrayMulti(s, instr);
            case OpCode::ARRAY_GET:         return emitArrayGet(s, instr);
            case OpCode::ARRAY_SET:         return emitArraySet(s);
            case OpCode::ARRAY_LENGTH:      return emitArrayLength(s);
            default:                        return false;
        }
    }

    bool emitArrayOps(JitEmissionState& s,
                      const bytecode::BytecodeProgram::Instruction& instr)
    {
        // MYT-211: array emitters use cc.invoke for their checked helpers and
        // jit_value_copy paths, and read stackBase via Mem(...). They are
        // not hint-aware, so flush before any of them runs. No-op when the
        // cache is empty (boxed mode) or when the previous emit already
        // flushed (e.g. label bind, helper invoke).
        flushAllHints(s);
        if (emitBasicArrayOps(s, instr)) return true;
        if (detail::emitTypedArrayOps(s, instr)) return true;
        return false;
    }
}
