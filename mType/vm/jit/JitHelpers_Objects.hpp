#pragma once
#include "JitContext.hpp"
#include <cstddef>
#include <string>

namespace vm::jit
{
    // Defined in JitHelpers_ObjectCalls.cpp. Called from jit_call_method
    // (same TU) and jit_call_method_ic (in JitHelpers_ObjectCallIC.cpp).
    bool trySpecializedCollectionCall(JitContext* ctx,
                                       const std::string& rawMethodName,
                                       size_t argCount);

    // MYT-654, MYT-724: an array or promise receiver (callArgs[0]) answers the
    // Object methods through ClasslessObjectMethods, as the interpreter does;
    // false for any other receiver. Any other method raises the interpreter's
    // RuntimeException. Defined in JitHelpers_ObjectCalls.cpp;
    // jit_call_method_ic reaches it through jit_call_method (such a receiver
    // has no shape to cache).
    bool tryClasslessObjectMethodCall(JitContext* ctx,
                                      const std::string& rawMethodName,
                                      size_t argCount);
}
