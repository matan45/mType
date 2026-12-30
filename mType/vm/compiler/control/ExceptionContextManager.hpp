#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <vector>

namespace vm::compiler::control
{
    // How the try and catch blocks of a statement ended: what follows its
    // finally block.
    enum class TryExit : uint8_t
    {
        NEXT,      // the statement after it
        THROWN,    // an exception that none of its catch blocks took
        RETURN,
        BREAK,
        CONTINUE
    };

    /**
     * The try statements around the code being compiled, in one function.
     */
    class ExceptionContextManager
    {
    public:
        // The way into a finally block. The locals (frame slots) keep what it
        // needs at its end; the block may call, await or throw in between.
        // A loop of the block, once compiled, takes the kind of a slot from
        // what the slot holds then. With a loop in it every way in sets all
        // three; without one, a slot nobody reads keeps what it held.
        struct FinallyEntry {
            size_t exitSlot;             // holds a TryExit
            size_t resultSlot;           // holds the value of a return
            size_t thrownSlot;           // holds the exception
            bool blockHasLoop;
            std::vector<size_t> jumps;   // to the start of the block
            std::set<TryExit> exits;     // the ones that occur
        };

        struct TryContext {
            size_t beginOffset;          // of its TRY_BEGIN
            uint32_t stackScopeDepth;    // stack-object scopes open around it
            std::optional<FinallyEntry> finallyEntry;
        };

        void enterTry(TryContext context);
        // Before the finally block compiles: a jump out of that block does
        // not run it again.
        TryContext exitTry();

        // The try being compiled when it has a finally block, else null.
        TryContext* currentFinally();

        // The innermost try that was entered at `offset` or later and has a
        // finally block: a jump out of what starts at `offset` runs that
        // block first. Null when there is none.
        TryContext* innermostFinallySince(size_t offset);

        // 0 = outermost try, 1 = first nested try, etc.
        uint32_t getNestingLevel() const;

    private:
        std::vector<TryContext> contextStack;
    };
}
