#include "LocalArrayFusionPass.hpp"
#include "../base/BytecodeOptimizationContext.hpp"
#include "../../bytecode/OpCode.hpp"

#include <cstdint>

namespace vm::optimization::passes
{
    using OpCode = vm::bytecode::OpCode;

    LocalArrayFusionPass::LocalArrayFusionPass()
        : BytecodePass("LocalArrayFusion", base::PassType::TRANSFORMATION)
    {
    }

    void LocalArrayFusionPass::optimize(bytecode::BytecodeProgram& program,
                                        base::BytecodeOptimizationContext& context)
    {
        const auto& functions = program.getFunctions();
        size_t totalInstructions = program.getInstructionCount();

        for (const auto& [name, meta] : functions)
        {
            size_t start = meta.startOffset;
            size_t end = start + meta.instructionCount;
            // Safety: cap end to actual instruction count (peephole may have removed instructions)
            if (end > totalInstructions)
                end = totalInstructions;

            for (size_t ip = start; ip < end; ++ip)
            {
                const auto& instr = program.getInstruction(ip);

                // LOAD_LOCAL X, ARRAY_LENGTH → ARRAY_LENGTH_LOCAL X
                if (instr.opcode == OpCode::LOAD_LOCAL && ip + 1 < end)
                {
                    const auto& next = program.getInstruction(ip + 1);
                    // A jump to the ARRAY_LENGTH brings its own array
                    // (`(c ? a : b).length`), so the pair is no pair.
                    if (next.opcode == OpCode::ARRAY_LENGTH && !program.isFusionUnsafeTarget(ip + 1))
                    {
                        uint64_t localIdx = instr.inlineOperands[0];
                        auto& mLoad = program.getMutableInstruction(ip);
                        mLoad.opcode = OpCode::NOP;
                        mLoad.clearOperands();
                        auto& mLen = program.getMutableInstruction(ip + 1);
                        mLen.opcode = OpCode::ARRAY_LENGTH_LOCAL;
                        mLen.setSingleOperand(localIdx);
                        recordTransformation();
                        context.setModified(true);
                        ip++; // skip the rewritten instruction
                        continue;
                    }
                }
            }
        }
    }
}
