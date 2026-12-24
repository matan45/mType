#pragma once

#include <asmjit/x86.h>

namespace vm::jit
{
    struct JitContext;
    using JitFunction = void (*)(JitContext*);

    // MYT-743: calls compiled code and stores where on the native stack the
    // code holds its return address. Its frames lie below that, at distances
    // known when it was compiled, so a stack trace can find the places of its
    // calls (JitCallSites) without the code storing any.
    using JitEntry = void (*)(JitContext* context, JitFunction code, const void* const** returnSlot);

    // The entry, made of native code in `runtime`: only the caller of compiled
    // code knows the address, and C++ has no name for it.
    JitEntry makeJitEntry(asmjit::JitRuntime& runtime);
}
