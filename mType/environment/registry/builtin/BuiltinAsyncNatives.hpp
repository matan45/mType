#pragma once
#include "../NativeRegistry.hpp"

namespace environment::registry::builtin
{
    // The built-in functions that give a promise or wait for one. delay(ms) gives a pending
    // Promise<void> that the event loop resolves after `ms` milliseconds;
    // delayReject(ms, exception) one that it rejects with that exception.
    // blockOn(promise) waits in code that is not async (VirtualMachine::blockOn).
    void registerAsyncNatives(NativeRegistry& registry);
}
