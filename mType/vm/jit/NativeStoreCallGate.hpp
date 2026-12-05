#pragma once
#include <cstddef>
#include <string>

namespace vm::jit::ic { struct MethodInlineCache; }

namespace vm::jit
{
    /**
     * MYT-617 / MYT-570: the JIT's inlined, direct and polymorphic-direct
     * method-call paths guard the receiver by ClassDefinition only. A
     * store-backed HashMap / HashSet has the same ClassDefinition as a
     * script-path one, so a call site warmed by a script-path map would run
     * the .mt body against a store-backed receiver's empty fields.
     *
     * Returns true when such a site must take the generic call instead,
     * whose helper (jit_call_method_ic) checks the native store first: the
     * cache holds a HashMap / HashSet entry and the method is one the store
     * intercepts. A store-backed receiver never fills an inline cache (every
     * path intercepts it first), so a HashMap entry always comes from a
     * script-path map, and subclasses never get a store (exact class name),
     * so checking the class name is complete.
     */
    bool siteMayReachNativeStore(const ic::MethodInlineCache& cache,
                                 const std::string& rawMethodName,
                                 size_t argCount);
}
