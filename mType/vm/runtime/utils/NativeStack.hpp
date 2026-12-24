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
     * frames differ in size by orders of magnitude (from ~100 bytes to
     * kMaxJitFrame), so a count of nested JIT frames
     * (VirtualMachine::MAX_JIT_NATIVE_DEPTH) cannot keep them inside the
     * stack: with 1 MB (the Windows default) a recursion of 200-250 frames
     * died with a native stack overflow. The VM measures the bytes as well
     * (VirtualMachine::canEnterJitNatively, and the emitted self-call guard)
     * and runs deeper calls in the interpreter.
     *
     * MYT-642: a recursion through nested interpreter loops (reflection's
     * Method.invoke, a lambda or constructor run by native code) uses native
     * stack in both tiers and has no interpreter to fall back to. The VM's
     * interop entry points (VirtualMachine::requireNativeStackForInterop)
     * raise the located "Stack overflow" error once less than
     * interopHeadroom() is left.
     *
     * That error, like any exception, must be able to leave through the
     * nested loops below it. MSVC runs a catch block on top of the frames it
     * has not unwound yet, and they stay until the block ends: a `throw;`
     * inside one handler per level stacks every level's exception dispatch on
     * the frames of all the levels below. The interop entry points therefore
     * never rethrow inside a catch block: they keep the exception
     * (std::current_exception), leave the block, restore the VM state and
     * rethrow from their own frame. Before, a user exception crossing ~45
     * reflective levels ended the process (0xC00000FD).
     */

    // The largest frame compiled code may have: the JIT does not compile a
    // function that needs more (jit::finalizeAndStore). Frames of real code
    // stay below 2 KB, those of generated classes with 300 fields below 6 KB.
    constexpr std::size_t kMaxJitFrame = 32 * 1024;

    // Bytes that must stay free to enter JIT-compiled code (another JIT frame,
    // however large, with what it calls before the next check) or to run the
    // JIT compiler or OSR. Below it the code runs in the interpreter.
    constexpr std::size_t kJitHeadroom = 256 * 1024 + kMaxJitFrame;

    // MYT-642: bytes that must stay free to start a nested interpreter loop
    // (VirtualMachine::invokeMethod and its siblings). Covers the level's own
    // frames up to the next check and the dispatch of the exception that
    // reports the overflow. Lower than kJitHeadroom: compiled code stops
    // nesting first and the interpreter takes over, so only calls that must
    // nest (native code calling back into the VM) get this far. A thread
    // with a small stack keeps less free: see interopHeadroom().
    constexpr std::size_t kInteropHeadroom = 128 * 1024;

    namespace detail
    {
        // Asks the platform (NativeStack.cpp); 0 when it does not say.
        std::uintptr_t computeLimit() noexcept;

        // kInteropHeadroom, or a quarter of the current thread's stack when
        // that is less (NativeStack.cpp).
        std::size_t computeInteropHeadroom() noexcept;

        // Constant-initialized, so a read is a plain thread-local load with
        // no initialization guard; 1 (never a real limit) means not computed
        // yet on this thread. Read on every JIT call that may nest natively.
        inline thread_local std::uintptr_t cachedLimit = 1;

        // SIZE_MAX means not computed yet on this thread.
        inline thread_local std::size_t cachedInteropHeadroom = SIZE_MAX;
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

    // MYT-642: the bytes the current thread keeps free to start a nested
    // interpreter loop; cached per thread. kInteropHeadroom, or a quarter of
    // the thread's stack when that is less: a host may call the VM from a
    // thread with a small stack (a job-system worker, a 128 KB default), and
    // asking for 128 KB there would refuse every call it makes.
    inline std::size_t interopHeadroom() noexcept
    {
        std::size_t headroom = detail::cachedInteropHeadroom;
        if (headroom == SIZE_MAX)
        {
            headroom = detail::computeInteropHeadroom();
            detail::cachedInteropHeadroom = headroom;
        }
        return headroom;
    }

    // Whether a nested interpreter loop may start here (always, when the
    // platform does not say where the stack ends).
    inline bool roomForInterop() noexcept
    {
        return remaining() >= interopHeadroom();
    }
}
