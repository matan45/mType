#pragma once
#include "../NativeRegistry.hpp"

namespace environment::registry::builtin
{
    // The built-in functions that give a promise. delay(ms) gives a pending
    // Promise<void> that the event loop resolves after `ms` milliseconds;
    // delayReject(ms, exception) one that it rejects with that exception.
    void registerAsyncNatives(NativeRegistry& registry);
}
