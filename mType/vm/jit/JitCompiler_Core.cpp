#include "JitCompiler.hpp"
#include "JitSupportedOpcodes.hpp"
#include <cstddef>
#include <cstdint>
#include "../bytecode/LambdaCaptures.hpp"
#include "../bytecode/OpCode.hpp"

namespace vm::jit
{
    using OpCode = bytecode::OpCode;

    namespace
    {
        // Of the instructions in [first, last], without the bodies of `lambdas`.
        OSRBailoutReason refusalOfRange(const bytecode::BytecodeProgram& program, size_t first, size_t last,
                                        const bytecode::LambdaCaptures& lambdas, OpCode& outOpcode)
        {
            for (size_t ip = first; ip <= last; ++ip)
            {
                if (lambdas.skipBody(ip)) continue;
                const OpCode opcode = program.getInstruction(ip).opcode;
                if (opcode == OpCode::LAMBDA && lambdas.assignsVariable)
                    return OSRBailoutReason::LAMBDA_ASSIGNS_VARIABLE;
                if (!supportsOpcode(opcode))
                {
                    outOpcode = opcode;
                    return OSRBailoutReason::UNSUPPORTED_OPCODE;
                }
            }
            return OSRBailoutReason::NONE;
        }
    }

    JitCompiler::JitCompiler() {}

    bool JitCompiler::awaits(const bytecode::BytecodeProgram::FunctionMetadata& meta,
                             const bytecode::BytecodeProgram& program)
    {
        const size_t end = meta.startOffset + meta.instructionCount;
        const auto lambdas = bytecode::lambdaCapturesOf(program, meta.startOffset, end);
        for (size_t ip = meta.startOffset; ip < end; ++ip)
        {
            if (!lambdas.skipBody(ip) && program.getInstruction(ip).opcode == OpCode::AWAIT) return true;
        }
        return false;
    }

    OSRBailoutReason JitCompiler::refusalOf(const bytecode::BytecodeProgram::FunctionMetadata& meta,
                                            const bytecode::BytecodeProgram& program, OpCode& outOpcode) const
    {
        if (meta.isNative) return OSRBailoutReason::UNSUPPORTED_OPCODE;
        if (meta.instructionCount == 0) return OSRBailoutReason::NONE;
        // Such a call cannot be put aside: the interpreter waits in place.
        if (!meta.isAsync && awaits(meta, program))
        {
            outOpcode = OpCode::AWAIT;
            return OSRBailoutReason::UNSUPPORTED_OPCODE;
        }
        const size_t end = meta.startOffset + meta.instructionCount;
        return refusalOfRange(program, meta.startOffset, end - 1,
                              bytecode::lambdaCapturesOf(program, meta.startOffset, end), outOpcode);
    }

    OSRBailoutReason JitCompiler::refusalOfLoop(size_t loopStartOffset, size_t loopEndOffset,
                                                const bytecode::BytecodeProgram& program, OpCode& outOpcode) const
    {
        return refusalOfRange(program, loopStartOffset, loopEndOffset,
                              bytecode::lambdaCapturesInLoop(program, loopStartOffset, loopEndOffset), outOpcode);
    }
}
