#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include "../bytecode/BytecodeProgram.hpp"

namespace vm::jit
{
    // MYT-743: where compiled code is while a call it made runs, by the address
    // that call returns to. Written when the code is compiled and read only
    // when an exception is made: the code that runs keeps no record of where
    // it is.
    class JitCallSites
    {
    public:
        struct Place
        {
            std::size_t instruction = 0;
            // In the body of an inlined callee: its name, and the place (an
            // index) of the call that it was inlined for.
            bytecode::FunctionNameHandle inlined = bytecode::INVALID_FN_HANDLE;
            std::uint32_t inlinedAt = 0;

            bool isInlined() const { return inlined != bytecode::INVALID_FN_HANDLE; }
        };

        struct Call
        {
            std::uint32_t returnOffset = 0;
            std::uint32_t place = 0;
            bool isRecursive = false;  // calls the function itself, with no C++ in between
        };

        // One native frame: the place in the compiled function, then those in
        // the bodies inlined there, the innermost last.
        using Frame = std::vector<Place>;

        JitCallSites() = default;
        // `calls` in the order of the code. `frameBytes`: from the return
        // address of a native frame to that of a call it makes; 0 when the
        // frame has no fixed size.
        JitCallSites(std::vector<Place> places, std::vector<Call> calls, std::size_t frameBytes);

        // The native frames of `code` that run, the outermost first.
        // `returnSlot` is where the outermost one holds its return address.
        std::vector<Frame> runningFrames(const void* code, const void* const* returnSlot) const;

    private:
        const Call* callReturningTo(std::uintptr_t offset) const;
        Frame frameAt(std::uint32_t place) const;

        std::vector<Place> places;
        std::vector<Call> calls;
        std::size_t frameBytes = 0;
    };
}
