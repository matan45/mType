#pragma once

#include <cstddef>

namespace constants {
    namespace call {
        // Inline capacity of SmallArgsBuffer used by interpreter method/function
        // dispatch paths. Calls with argCount <= this threshold avoid a heap
        // allocation for the args buffer. Larger calls spill to unique_ptr.
        //
        // Chosen empirically: sizeof(value::Value) == 16 so the inline buffer
        // is 128 bytes per call frame. Raising this bloats stack per call.
        // The JIT's JitContext::MAX_CALL_ARGS is independent and covers every
        // JIT-compiled call by design (JIT bails out above its ceiling).
        constexpr size_t INLINE_ARGS_CAPACITY = 8;

        // MYT-630 (item 2): the native `hashCode(this)` compiles to inside a
        // class's own zero-argument hashCode(): the object's hash without
        // that method (its fields' hash). BuiltinNatives registers it; the
        // `__` prefix keeps it out of library exports and user code.
        constexpr const char* DEFAULT_HASH_CODE_NATIVE = "__defaultHashCode";

        // MYT-726: Object's default equals on (this, other), the same for a
        // class's own equals; the body of a synthetic equals that covers the
        // fields an inherited one would miss (ObjectEqualityDelegate).
        constexpr const char* DEFAULT_EQUALS_NATIVE = "__defaultEquals";

        // Whether two values are objects of one runtime class: the first test
        // of a generated equals (StructuralEqualityCodegen).
        constexpr const char* SAME_CLASS_NATIVE = "__sameClass";

        // The hash of a primitive, as its box class gives it: a generated
        // hashCode needs no import of the box class.
        constexpr const char* VALUE_HASH_NATIVE = "__valueHash";

        // `__builtin__indexOf` is the native `indexOf`, also in a program with
        // a function indexOf: standard library source calls it by this name
        // there (LibraryNativeCalls). NativeRegistry resolves the prefix.
        constexpr const char* BUILTIN_PREFIX = "__builtin__";
    }
}
