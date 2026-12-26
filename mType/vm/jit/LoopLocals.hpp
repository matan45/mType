#pragma once
#include <cstddef>
#include <vector>
#include "OSRState.hpp"

namespace vm::bytecode
{
    class BytecodeProgram;
    struct LambdaCaptures;
}

namespace vm::jit
{
    struct JitEmissionState;

    // The locals of the frame that the loop [loopStart, loopEnd] itself names.
    // Only these are handed to its compiled code and back: a script has one
    // frame for all its variables, and loading each of them in each of its
    // loops made the compile time grow with the square of its size.
    std::vector<LocalSlotInfo> localsOfLoop(const std::vector<LocalSlotInfo>& frame,
                                            const bytecode::BytecodeProgram& program,
                                            size_t loopStart, size_t loopEnd,
                                            const bytecode::LambdaCaptures& lambdas);

    // Whether compiled code uses a local that it was not handed: a loop, of
    // which localsOfLoop missed an instruction. It cannot be compiled then.
    bool isMissingLocal(const JitEmissionState& s, size_t slot);
}
