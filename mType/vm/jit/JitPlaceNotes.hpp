#pragma once

#include <asmjit/x86.h>
#include <cstddef>
#include "JitCallSites.hpp"

namespace vm::jit
{
    struct InlineFrame;
    struct JitEmissionState;

    // MYT-743: the place of an emitted instruction, as JitCallSites::Place. The
    // asmjit nodes of the calls it makes point at it until the code is
    // finalized; it lives as long as they do.
    struct JitPlaceNote
    {
        std::size_t instruction = 0;
        bytecode::FunctionNameHandle inlined = bytecode::INVALID_FN_HANDLE;
        const JitPlaceNote* inlinedAt = nullptr;
    };

    // For the callee whose body is emitted next (the last of s.inlineStack):
    // it is inlined for the call at s.currentIP.
    void noteInlinedCallee(JitEmissionState& s);

    // Gives the calls emitted after `before` the place of `instruction`. Those
    // that have one already belong to a body inlined there.
    void notePlaceOfCalls(JitEmissionState& s, const asmjit::BaseNode* before, std::size_t instruction);

    // Finalizes the code, as Compiler::finalize does, and collects its calls.
    asmjit::Error finalizeWithCallSites(asmjit::x86::Compiler& cc, const asmjit::CodeHolder& code, JitCallSites& sites);
}
