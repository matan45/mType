#pragma once
#include <cstddef>
#include <cstdint>

namespace vm::runtime::utils::nativeStack
{
    /**
     * MYT-637: how much of the current thread's native (C++) stack is left.
     *
     * Interpreted calls live on the VM's own call stack, but JIT-compiled
     * code, the JIT compiler itself and OSR run on the native stack. JIT
     * frames differ in size by an order of magnitude (a primitive frame is
     * ~1-4 KB, a boxed or async one ~10 KB), so a count of nested JIT frames
     * (VirtualMachine::MAX_JIT_NATIVE_DEPTH) cannot keep them inside the
     * stack: with 1 MB (the Windows default) a recursion of 200-250 frames
     * died with a native stack overflow. The VM measures the bytes as well
     * (VirtualMachine::canEnterJitNatively, and the emitted self-call guard)
     * and runs deeper calls in the interpreter.
     *
     * Not covered: a recursion through nested interpreter loops (reflection's
     * Method.invoke, a lambda run by native code) uses native stack in both
     * tiers. An error thrown there cannot be raised safely: its interop
     * frames each catch and rethrow, and MSVC runs a catch on top of the
     * frames it has not unwound yet, so the rethrows themselves exhaust the
     * stack.
     */

    // Bytes that must stay free to enter JIT-compiled code (another JIT frame,
    // with what it calls before the next check) or to run the JIT compiler or
    // OSR. Below it the code runs in the interpreter.
    constexpr std::size_t kJitHeadroom = 256 * 1024;

    namespace detail
    {
        // Asks the platform (NativeStack.cpp); 0 when it does not say.
        std::uintptr_t computeLimit() noexcept;

        // Constant-initialized, so a read is a plain thread-local load with
        // no initialization guard; 1 (never a real limit) means not computed
        // yet on this thread. Read on every JIT call that may nest natively.
        inline thread_local std::uintptr_t cachedLimit = 1;
    }

    // The lowest address the current thread's stack can grow to, kept clear
    // of the guard pages; cached per thread. 0 when the platform does not
    // say (then remaining() is unlimited).
    inline std::uintptr_t limit() noexcept
    {
        std::uintptr_t low = detail::cachedLimit;
        if (low == 1)
        {
            low = detail::computeLimit();
            detail::cachedLimit = low;
        }
        return low;
    }

    // The lowest stack address at which JIT code may start another frame
    // (limit() + kJitHeadroom); 0 when unknown, which never trips. Read by
    // the emitted self-call guard through JitContext::nativeStackFloor.
    inline std::uintptr_t jitFloor() noexcept
    {
        const std::uintptr_t low = limit();
        return low == 0 ? 0 : low + kJitHeadroom;
    }

    // Bytes between the caller's frame and limit(); SIZE_MAX when unknown.
    inline std::size_t remaining() noexcept
    {
        const std::uintptr_t low = limit();
        if (low == 0)
        {
            return SIZE_MAX;
        }
        // The address of a local stands for the current stack pointer.
        const auto here = reinterpret_cast<std::uintptr_t>(&low);
        return here > low ? static_cast<std::size_t>(here - low) : 0;
    }
}
