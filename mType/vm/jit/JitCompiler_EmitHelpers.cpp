#include "JitEmissionState.hpp"
#include <asmjit/x86.h>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include "JitCodeCache.hpp"
#include "JitHelpers.hpp"
#include "JitPlaceNotes.hpp"
#include "../bytecode/OpCode.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueBridge.hpp"
#include "../../value/ValueObject.hpp"

namespace vm::jit
{
    using namespace asmjit;
    using namespace asmjit::x86;
    using OpCode = bytecode::OpCode;

    void emitInstruction(JitEmissionState& s, const bytecode::BytecodeProgram::Instruction& instr,
                         const ExitHandler& onExit)
    {
        s.emittedOpcode = static_cast<uint8_t>(instr.opcode);
        const BaseNode* before = s.cc.cursor();
        const size_t instruction = s.currentIP;
        const bool handled = emitCoreOps(s, instr) || emitArithmeticOps(s, instr) ||
                             emitControlFlowOps(s, instr, onExit) || emitObjectOps(s, instr);
        // Checked after the fact: the code is dropped, so nothing it writes past
        // the operand stack's end is ever written.
        if (!handled || !checkOpStackHeadroom(s, 0)) s.compileFailed = true;
        emitMissedExitCheck(s);
        notePlaceOfCalls(s, before, instruction);
    }

    void emitValueDestroy(JitEmissionState& s, int slotOffset)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        Gp addr = cc.new_gp64();
        cc.lea(addr, Mem(s.boxedBase, static_cast<int32_t>(slotOffset * valueSize)));
        InvokeNode* inv;
        cc.invoke(Out(inv), reinterpret_cast<uint64_t>(jit_value_destroy),
                  FuncSignature::build<void, value::Value*>());
        inv->set_arg(0, addr);
    }

    void emitReturnValueCopyBoxed(JitEmissionState& s)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        Gp retAddr = cc.new_gp64();
        cc.lea(retAddr, Mem(s.ctxPtr, offsetof(JitContext, returnValue)));
        Gp destAddr = cc.new_gp64();
        cc.lea(destAddr, Mem(s.boxedBase, static_cast<int32_t>(s.stackDepth * valueSize)));
        // Moved: a copy left in the context would keep the object alive until
        // the next call.
        InvokeNode* moveInv;
        cc.invoke(Out(moveInv), reinterpret_cast<uint64_t>(jit_value_move),
                  FuncSignature::build<void, value::Value*, value::Value*>());
        moveInv->set_arg(0, destAddr);
        moveInv->set_arg(1, retAddr);

        s.slotTypes.push_back(SlotType::BOXED);
        s.stackDepth++;
    }

    Gp emitGetBoxedValueAddr(JitEmissionState& s, int stackIdx, SlotType valType)
    {
        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;
        Gp addr = cc.new_gp64();
        if (!isBoxedSlotType(valType))
        {
            cc.lea(addr, Mem(s.ctxPtr, offsetof(JitContext, callArgs)));
            emitBox(s, addr, stackIdx, valType);
        }
        else
        {
            cc.lea(addr, Mem(s.boxedBase, static_cast<int32_t>(stackIdx * valueSize)));
        }
        return addr;
    }

    std::unordered_map<size_t, Label> createJumpLabels(
        Compiler& cc, const bytecode::BytecodeProgram& program,
        size_t startOffset, size_t endOffset,
        size_t rangeStart, size_t rangeEnd)
    {
        std::unordered_map<size_t, Label> labels;
        for (size_t ip = startOffset; ip < endOffset; ++ip)
        {
            const auto& instr = program.getInstruction(ip);
            if (instr.opcode == OpCode::JUMP || instr.opcode == OpCode::JUMP_IF_FALSE ||
                instr.opcode == OpCode::JUMP_IF_TRUE ||
                instr.opcode == OpCode::JUMP_IF_NULL ||
                instr.opcode == OpCode::JUMP_IF_FALSE_OR_POP ||
                instr.opcode == OpCode::JUMP_IF_TRUE_OR_POP ||
                instr.opcode == OpCode::JUMP_BACK)
            {
                if (instr.hasOperands())
                {
                    size_t target = instr.inlineOperands[0];
                    if (target >= rangeStart && target <= rangeEnd &&
                        labels.find(target) == labels.end())
                    {
                        labels[target] = cc.new_label();
                    }
                }
            }
        }
        return labels;
    }

    std::unordered_set<size_t> collectBackEdgeTargets(
        const bytecode::BytecodeProgram& program,
        size_t startOffset, size_t endOffset)
    {
        std::unordered_set<size_t> targets;
        for (size_t ip = startOffset; ip < endOffset; ++ip)
        {
            const auto& instr = program.getInstruction(ip);
            if (instr.opcode == OpCode::JUMP_BACK && instr.hasOperands())
            {
                targets.insert(instr.inlineOperands[0]);
            }
        }
        return targets;
    }

    void emitMemoryInit(Compiler& cc, JitFrameExtent& extent, Gp localsBase, Gp boxedBase)
    {
        Gp initBase = cc.new_gp64();
        cc.mov(initBase, localsBase);
        Gp initCount = cc.new_gp64();
        extent.loadLocalCount(cc, initCount);
        InvokeNode* initLocals;
        cc.invoke(Out(initLocals), reinterpret_cast<uint64_t>(jit_locals_init),
                  FuncSignature::build<void, value::Value*, size_t>());
        initLocals->set_arg(0, initBase);
        initLocals->set_arg(1, initCount);

        Gp bsBase = cc.new_gp64();
        cc.mov(bsBase, boxedBase);
        Gp bsCount = cc.new_gp64();
        extent.loadOperandCount(cc, bsCount);
        InvokeNode* initBoxed;
        cc.invoke(Out(initBoxed), reinterpret_cast<uint64_t>(jit_locals_init),
                  FuncSignature::build<void, value::Value*, size_t>());
        initBoxed->set_arg(0, bsBase);
        initBoxed->set_arg(1, bsCount);
    }

    // MYT-163 Phase F-a inline-emission helpers.
    //
    // MYT-190 Phase 2 (re-inlines the MYT-169 extract under tagged Value).
    // The receiver's shared_ptr<ObjectInstance> / shared_ptr<ValueObject>
    // lives two indirections below the Value: payload_.ptr points to a
    // TypedBridge whose held_ member is the shared_ptr, whose first qword
    // (MSVC shared_ptr._Ptr) is the raw T*.
    //
    // All offsets are queried from the owning C++ types (not baked into
    // emitted code), so layout changes remain a single source-of-truth in
    // ValueBridge.hpp / ValueType.hpp.
    static Gp emitInlineExtractClassDef(JitEmissionState& s, int receiverStackIdx,
                                        asmjit::Label slowLabel)
    {
        using ObjBridge = value::TypedBridge<
            value::BridgeKind::OBJECT_INSTANCE,
            std::shared_ptr<runtimeTypes::klass::ObjectInstance>>;
        using ValBridge = value::TypedBridge<
            value::BridgeKind::VALUE_OBJECT,
            std::shared_ptr<value::ValueObject>>;

        auto& cc = s.cc;
        constexpr size_t valueSize = JitEmissionState::VALUE_SIZE;

        Gp receiverAddr = cc.new_gp64();
        cc.lea(receiverAddr, Mem(s.boxedBase,
                                  static_cast<int32_t>(receiverStackIdx * valueSize)));

        Gp bridge = cc.new_gp64();
        cc.mov(bridge, qword_ptr(receiverAddr,
                                 static_cast<int32_t>(value::Value::payloadOffset())));
        cc.test(bridge, bridge);
        cc.jz(slowLabel);

        Gp tag = cc.new_gp32();
        cc.movzx(tag, byte_ptr(receiverAddr, 0));

        Label lblValueObj = cc.new_label();
        // MYT-208: STACK_OBJECT branch — `bridge` field actually holds a raw
        // ObjectInstance* (the union's stackObject member is at the payload
        // offset), so skip the heldOffset indirection and read ClassDef
        // directly. ClassDef offset on ObjectInstance is identical regardless
        // of how we got the raw pointer.
        Label lblStackObj = cc.new_label();
        Label lblMerge    = cc.new_label();

        cc.cmp(tag, static_cast<int32_t>(value::ValueType::VALUE_OBJECT));
        cc.je(lblValueObj);
        cc.cmp(tag, static_cast<int32_t>(value::ValueType::STACK_OBJECT));
        cc.je(lblStackObj);
        cc.cmp(tag, static_cast<int32_t>(value::ValueType::OBJECT));
        cc.jne(slowLabel);

        Gp rawPtr   = cc.new_gp64();
        Gp classDef = cc.new_gp64();

        cc.mov(rawPtr, qword_ptr(bridge,
                                 static_cast<int32_t>(ObjBridge::heldOffset())));
        cc.test(rawPtr, rawPtr);
        cc.jz(slowLabel);
        cc.mov(classDef, qword_ptr(rawPtr,
                                    static_cast<int32_t>(
                                        runtimeTypes::klass::ObjectInstance::classDefinitionMemberOffset())));
        cc.jmp(lblMerge);

        cc.bind(lblValueObj);
        cc.mov(rawPtr, qword_ptr(bridge,
                                 static_cast<int32_t>(ValBridge::heldOffset())));
        cc.test(rawPtr, rawPtr);
        cc.jz(slowLabel);
        cc.mov(classDef, qword_ptr(rawPtr,
                                    static_cast<int32_t>(
                                        value::ValueObject::classDefinitionMemberOffset())));
        cc.jmp(lblMerge);

        // STACK_OBJECT: bridge already IS the raw ObjectInstance* — `bridge`
        // and `payload.stackObject` share the same union offset.
        cc.bind(lblStackObj);
        cc.mov(classDef, qword_ptr(bridge,
                                    static_cast<int32_t>(
                                        runtimeTypes::klass::ObjectInstance::classDefinitionMemberOffset())));

        cc.bind(lblMerge);
        return classDef;
    }

    void emitInlineShapeGuard(JitEmissionState& s, int receiverStackIdx,
                              const void* expectedShape, asmjit::Label slowLabel)
    {
        auto& cc = s.cc;
        Gp actualShape = emitInlineExtractClassDef(s, receiverStackIdx, slowLabel);

        Gp expectedReg = cc.new_gp64();
        cc.mov(expectedReg, reinterpret_cast<uint64_t>(expectedShape));
        cc.cmp(actualShape, expectedReg);
        cc.jne(slowLabel);
    }

    // MYT-165 (Phase F-c): extract the receiver's ClassDefinition pointer once
    // and return it in a reusable Gp register. The POLY emitter calls this
    // before the guard chain so the N shape-compares all share a single
    // extract instead of N. MYT-169: inlined extract, no helper call.
    //
    // Old helper returned nullptr on non-ObjectInstance / non-ValueObject
    // receivers and the subsequent cmp mismatched; we preserve that contract
    // here by steering the variant/null failure paths to a local "set classDef
    // to 0" block so the POLY guard chain's N immediate-compares still
    // mismatch naturally and fall through to its slowLabel.
    Gp emitExtractReceiverClassDef(JitEmissionState& s, int receiverStackIdx)
    {
        auto& cc = s.cc;
        Label lblBad  = cc.new_label();
        Label lblDone = cc.new_label();
        Gp classDef = emitInlineExtractClassDef(s, receiverStackIdx, lblBad);
        cc.jmp(lblDone);
        cc.bind(lblBad);
        cc.xor_(classDef, classDef);  // classDef := 0 → all compares mismatch
        cc.bind(lblDone);
        return classDef;
    }

    // MYT-165 (Phase F-c): emit a single cmp/jne against the pre-extracted
    // classDef register. Used for each link of the POLY guard chain; the last
    // link's missLabel is the slow-path helper call, intermediate links jump
    // to the next-shape check label.
    void emitInlineShapeGuardReusingClassDef(JitEmissionState& s,
                                              Gp classDefReg,
                                              const void* expectedShape,
                                              asmjit::Label missLabel)
    {
        auto& cc = s.cc;
        Gp expectedReg = cc.new_gp64();
        cc.mov(expectedReg, reinterpret_cast<uint64_t>(expectedShape));
        cc.cmp(classDefReg, expectedReg);
        cc.jne(missLabel);
    }
}
