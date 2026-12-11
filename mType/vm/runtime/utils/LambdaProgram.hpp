#pragma once
// MYT-636: the program a lambda's code runs in.
//
// A lambda's instructionPointer is an offset into the program whose LAMBDA
// instruction created it (BytecodeLambda::definingProgram). Its call frame must
// carry that program's index, and the VM must execute that program, whatever
// program the caller is in: a lambda written in a .mtcLib is called by the
// library's own code and by the consumer's, and a consumer's lambda is called
// by library code. The frame used to keep index 0 (the main program), so the
// first call the lambda made switched back to the main program on return and
// the rest of the lambda ran the main program's instructions.

#include <cstddef>
#include <vector>
#include "../context/ExecutionContext.hpp"
#include "../../bytecode/BytecodeProgram.hpp"

namespace vm::runtime::utils
{
    struct LambdaProgram
    {
        const bytecode::BytecodeProgram* program;
        size_t index;
    };

    // The program and loaded-program index the lambda runs in. The pointer is
    // the truth; definingProgramIndex is refreshed when an unloaded library
    // shifted the indices. A lambda that records no program, or whose program
    // is no longer loaded, keeps the caller's program (the behaviour before
    // MYT-636).
    inline LambdaProgram resolveLambdaProgram(BytecodeLambda& lambda,
                                              const std::vector<const bytecode::BytecodeProgram*>& loaded,
                                              const bytecode::BytecodeProgram* callerProgram,
                                              size_t callerIndex)
    {
        const bytecode::BytecodeProgram* defining = lambda.definingProgram;
        if (!defining)
        {
            return {callerProgram, callerIndex};
        }
        if (lambda.definingProgramIndex < loaded.size() && loaded[lambda.definingProgramIndex] == defining)
        {
            return {defining, lambda.definingProgramIndex};
        }
        for (size_t i = 0; i < loaded.size(); ++i)
        {
            if (loaded[i] == defining)
            {
                lambda.definingProgramIndex = i;
                return {defining, i};
            }
        }
        return {callerProgram, callerIndex};
    }
}
