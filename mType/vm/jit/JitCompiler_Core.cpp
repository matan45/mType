#include "JitCompiler.hpp"
#include "JitSupportedOpcodes.hpp"
#include <cstddef>
#include <cstdint>
#include "../bytecode/OpCode.hpp"

namespace vm::jit
{
    using OpCode = bytecode::OpCode;

    JitCompiler::JitCompiler() {}

    bool JitCompiler::canCompile(const bytecode::BytecodeProgram::FunctionMetadata& meta,
                                  const bytecode::BytecodeProgram& program,
                                  OpCode* outOpcode) const
    {
        if (meta.isNative)
            return false;

        size_t endOffset = meta.startOffset + meta.instructionCount;
        if (endOffset > meta.startOffset && program.suspendsWithin(meta.startOffset, endOffset - 1))
        {
            if (outOpcode) *outOpcode = OpCode::AWAIT;
            return false;
        }

        for (size_t ip = meta.startOffset; ip < endOffset; ++ip)
        {
            const auto& instr = program.getInstruction(ip);
            if (!supportsOpcode(instr.opcode))
            {
                if (outOpcode) *outOpcode = instr.opcode;
                return false;
            }
        }
        return true;
    }

    bool JitCompiler::canCompileLoopOSR(size_t loopStartOffset, size_t loopEndOffset,
                                         const bytecode::BytecodeProgram& program,
                                         OpCode* outOpcode) const
    {
        if (program.suspendsWithin(loopStartOffset, loopEndOffset))
        {
            if (outOpcode) *outOpcode = OpCode::AWAIT;
            return false;
        }
        for (size_t ip = loopStartOffset; ip <= loopEndOffset; ++ip)
        {
            const auto& instr = program.getInstruction(ip);
            if (!supportsOpcode(instr.opcode))
            {
                if (outOpcode) *outOpcode = instr.opcode;
                return false;
            }
        }
        return true;
    }
}
