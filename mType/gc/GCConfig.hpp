#pragma once

#include <cstddef>
#include <cstdint>

namespace gc
{
    namespace config
    {
        // Collection triggers
        constexpr size_t ALLOCATION_THRESHOLD = 10000;      // Trigger after N allocations
        constexpr size_t SUSPECT_THRESHOLD = 1000;          // Trigger when suspect list reaches N
        constexpr size_t MEMORY_THRESHOLD_MB = 100;         // Trigger at N MB heap usage

        // Adaptive backoff
        constexpr size_t MAX_BACKOFF_EXPONENT = 5;              // Caps backoff multiplier at 2^5 = 32x

        // A collection looks at every tracked object, so the next one waits for
        // one new object or suspect per this many in use. The cost of all
        // collections then grows with the number of objects, not its square.
        constexpr size_t OBJECTS_IN_USE_PER_NEW_ONE = 2;

        // Collection limits
        // A collection takes suspects for this long, or for as long as the last
        // one needed for what it cannot leave out, if that is more. To examine
        // what was found from them takes about as long again.
        constexpr size_t SUSPECT_MARKING_TIME_MS = 25;
        // Suspects it had no time for get their turn at once if at least one
        // object in so many that it looked at was garbage ...
        constexpr size_t LOOKED_AT_PER_GARBAGE = 4;
        // ... and otherwise when the program has run this many times as long as
        // the collection took.
        constexpr size_t RUN_TIME_PER_UNFINISHED_COLLECTION = 4;

        // Suspect buffer configuration
        constexpr size_t SUSPECT_BUFFER_INITIAL_SIZE = 256;

        // VM integration
        constexpr size_t GC_CHECK_INTERVAL = 1000;          // Instructions between GC checks

        // Object colors for cycle detection (Bacon algorithm)
        enum class ObjectColor : uint8_t
        {
            BLACK = 0,    // Definitely reachable
            WHITE = 1,    // Potentially garbage (candidate for collection)
            GRAY = 2,     // In process of being scanned
            PURPLE = 3    // Potential cycle root (refcount decremented but not zero)
        };

        // Object type tags for polymorphic traversal
        enum class GCObjectType : uint8_t
        {
            UNKNOWN = 0,
            OBJECT_INSTANCE = 1,
            BYTECODE_LAMBDA = 2,
            NATIVE_ARRAY = 3,
            FLAT_MULTI_ARRAY = 4,
            SPARSE_MULTI_ARRAY = 5,
            PROMISE_VALUE = 6,
            ASYNC_CONTINUATION,  // a call that waits at an await
            SHARED_FRAME,        // the variables of a call that its lambdas share
        };
    }
}
