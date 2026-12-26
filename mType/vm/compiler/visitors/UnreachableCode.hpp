#pragma once
#include "CompilerContext.hpp"
#include <cstddef>
#include <optional>

namespace vm::compiler::visitors
{
    /**
     * Code that can never run is checked like any other and leaves nothing in
     * the program. What compiles while this exists is taken back at its end:
     * the bytecode, the jumps out of the loops, switches and try statements
     * around it, its null facts and its locals.
     */
    class UnreachableCode
    {
    public:
        // The locals of a case stay known: the cases after it see them.
        enum class Locals
        {
            TAKEN_BACK,
            STAY
        };

        explicit UnreachableCode(CompilerContext& context, Locals locals = Locals::TAKEN_BACK);
        ~UnreachableCode();
        UnreachableCode(const UnreachableCode&) = delete;
        UnreachableCode& operator=(const UnreachableCode&) = delete;

    private:
        struct SavedLocals
        {
            variables::VariableTracker variables;
            size_t maxLocalSlot;
        };

        CompilerContext& ctx;
        bytecode::BytecodeProgram::Checkpoint program;
        control::LoopContextManager loops;
        control::SwitchContextManager switches;
        control::ExceptionContextManager tries;
        types::NullNarrowingTracker nullFacts;
        std::optional<SavedLocals> locals;
    };
}
