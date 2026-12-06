#pragma once

namespace vm::jit
{
    // MYT-613: drops the per-class field-index cache of the JIT's iterator
    // fast paths (JitHelpers_Iterators.cpp). The cache is keyed by
    // ClassDefinition*, so it must not outlive the class definitions:
    // VirtualMachine::reset() and ~VirtualMachine() call this.
    void clearIteratorSlotCache();
}
