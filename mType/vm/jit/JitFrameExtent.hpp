#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
#include <asmjit/x86.h>

namespace vm::jit
{
    // The slots a compiled frame really uses. What a body needs is known only
    // after it is emitted, inlined callees included, so the frame is opened
    // with the most it may need, and finish() cuts the stack areas and the
    // counts that initialise and clean the boxed slots down to what was used.
    //
    // A count that is too small would let the code write outside its frame, so
    // finish() refuses a body with a memory operand past the end of an area.
    // It sees the operands that name one of the three base registers. It does
    // not see what is done with an address once it is in another register:
    //   - the address of one slot, used in place or passed to a helper (the lea
    //     that makes it is seen, and nothing touches the slot's neighbour);
    //   - jit_string_build walks its operands, slots that were all pushed and so
    //     lie below the deepest one;
    //   - jit_locals_init and jit_locals_cleanup walk an area from its start,
    //     by the counts finish() fills in.
    // Register spills are asmjit's own slots, which it places after finish().
    class JitFrameExtent
    {
    public:
        JitFrameExtent() = default;
        JitFrameExtent(size_t localCount, size_t localStride)
            : localSlots(localCount), localStride(localStride) {}

        // An area of the frame and the register that holds its address.
        void setLocals(const asmjit::x86::Mem& area, const asmjit::x86::Gp& base);
        void setOperands(const asmjit::x86::Mem& area, const asmjit::x86::Gp& base);
        void setBoxed(const asmjit::x86::Mem& area, const asmjit::x86::Gp& base);

        // Where a frame without boxed slots puts the Values of a call.
        void setArguments(const asmjit::x86::Mem& area);
        asmjit::x86::Mem argument(size_t index);

        // Loads the number of slots into `reg`; finish() fills it in.
        void loadLocalCount(asmjit::x86::Compiler& cc, const asmjit::x86::Gp& reg);
        void loadOperandCount(asmjit::x86::Compiler& cc, const asmjit::x86::Gp& reg);

        // An inlined callee uses the local slots below `end`.
        void useLocals(size_t end);

        // False when the code reaches outside the frame.
        [[nodiscard]] bool finish(asmjit::x86::Compiler& cc, size_t operandSlots);

    private:
        struct Area
        {
            asmjit::x86::Mem memory;
            asmjit::x86::Gp base;  // not valid: the frame has no such area
            size_t bytes = 0;
        };

        static void resize(asmjit::x86::Compiler& cc, Area& area, size_t bytes);
        bool staysInside(const asmjit::x86::Compiler& cc) const;
        bool isInside(const asmjit::Operand_& operand) const;

        size_t localSlots = 0;
        size_t localStride = 0;
        Area locals;
        Area operands;
        Area boxed;
        asmjit::x86::Mem arguments;
        size_t argumentSlots = 0;
        bool hasArguments = false;
        std::vector<asmjit::InstNode*> localCounts;
        std::vector<asmjit::InstNode*> operandCounts;
    };

    // finish() for a compiled body, counting the refusals.
    bool closeFrame(JitFrameExtent& extent, asmjit::x86::Compiler& cc, size_t operandSlots);

    // Bodies refused so far, which no correct emitter causes. The test runner
    // fails when the count is not 0.
    uint64_t frameEscapeCount();
}
