#pragma once
#include <cstdint>

namespace vm::runtime
{
    // Runtime-toggleable behavior. Defaults match optimal behavior; flipping
    // a flag here forces the interpreter and JIT to fall back to the pre-
    // optimization codepath without rebuilding.
    struct RuntimeFlags
    {
        // When true, STACK_SCOPE_ENTER / STACK_SCOPE_LEAVE opcodes are treated
        // as no-ops by both the interpreter and JIT helpers. Stack-promoted
        // NEW_STACK allocations then live until frame teardown (the pre-
        // per-scope-release behavior — useful for A/B comparison without
        // recompiling). MYT-629: process-wide by design (a command-line
        // switch), shared by every interpreter of the process.
        static inline bool disableStackScopeRelease = false;

        // Calls of a function and iterations of a loop before the JIT compiles
        // it (--jit-threshold, --osr-threshold); 0 keeps the defaults. Low
        // values run a whole test suite in compiled code.
        static inline uint32_t jitThreshold = 0;
        static inline uint32_t osrThreshold = 0;
    };
}
