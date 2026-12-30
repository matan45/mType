#include "LoopLocals.hpp"

#include <algorithm>
#include "JitEmissionState.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../bytecode/LambdaCaptures.hpp"
#include "../bytecode/OpCodeOperands.hpp"

namespace vm::jit
{
    using OpCode = bytecode::OpCode;

    namespace
    {
        // Where the interpreter has rewritten an instruction, the slot is not
        // always an operand any more.
        void addRuntimeOnlySlots(const bytecode::BytecodeProgram& program, size_t ip, std::vector<size_t>& slots)
        {
            const auto& instr = program.getInstruction(ip);
            switch (instr.opcode)
            {
                case OpCode::LOAD_LOCAL_INT:
                case OpCode::LOAD_LOCAL_FLOAT:
                case OpCode::LOAD_LOCAL_BOOL:
                case OpCode::LOAD_LOCAL_BOXED_INST:
                case OpCode::STORE_LOCAL_INT:
                case OpCode::STORE_LOCAL_FLOAT:
                case OpCode::STORE_LOCAL_BOOL:
                case OpCode::STORE_LOCAL_BOXED_INST:
                    slots.push_back(static_cast<size_t>(instr.inlineOperands[0]));
                    break;
                case OpCode::LOAD_LOCAL_CALL_CACHED:
                case OpCode::LOAD_LOCAL_CALL_POLY_CACHED:
                case OpCode::LOAD_LOCAL_GET_FIELD_CACHED:
                    if (const auto* state = program.findCachedState(ip)) slots.push_back(state->fusedSlot);
                    break;
                default:
                    break;
            }
        }

        void addSlots(const bytecode::BytecodeProgram& program, size_t ip, std::vector<size_t>& slots)
        {
            const auto& instr = program.getInstruction(ip);
            const auto operands = bytecode::operandsOf(instr.opcode);
            for (size_t i = 0; i < operands.kinds.size() && i < instr.numOperands(); ++i)
            {
                if (operands.kinds[i] == bytecode::OperandKind::LOCAL)
                    slots.push_back(static_cast<size_t>(instr.operandAt(i)));
            }
            if (instr.opcode == OpCode::LAMBDA)
            {
                // The captured slots (see LambdaExecutor).
                for (size_t i = 0; i < instr.operandAt(2); ++i)
                    slots.push_back(static_cast<size_t>(instr.operandAt(5 + i)));
            }
            addRuntimeOnlySlots(program, ip, slots);
        }
    }

    std::vector<LocalSlotInfo> localsOfLoop(const std::vector<LocalSlotInfo>& frame,
                                            const bytecode::BytecodeProgram& program,
                                            size_t loopStart, size_t loopEnd,
                                            const bytecode::LambdaCaptures& lambdas)
    {
        std::vector<size_t> slots;
        for (size_t ip = loopStart; ip <= loopEnd; ++ip)
        {
            if (!lambdas.skipBody(ip)) addSlots(program, ip, slots);
        }
        std::ranges::sort(slots);

        std::vector<LocalSlotInfo> locals;
        std::ranges::copy_if(frame, std::back_inserter(locals), [&slots](const LocalSlotInfo& local) {
            return std::ranges::binary_search(slots, local.slot);
        });
        return locals;
    }

    bool isMissingLocal(const JitEmissionState& s, size_t slot)
    {
        // The locals of an inlined callee are its own.
        return s.isOSRCompilation && s.inlineLocalsBase == 0 &&
               !std::ranges::binary_search(s.loopLocals, slot);
    }
}
