// Iterator<T> - Interface for iterating over a collection
// Provides standard iteration protocol used by enhanced for-loops
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::iterator). Rename here and there together, or the
// stdlibContractNames test in CollectionsTestSuite fails.
//   interface: Iterator   methods: hasNext/0, next/0, close/0 (ITERATOR_* opcodes)

interface Iterator<T> {
    // Returns true if the iteration has more elements
    function hasNext(): bool;

    // Returns the next element in the iteration
    // Should only be called when hasNext() returns true
    function next(): T;

    // Optional: Close/cleanup the iterator
    // Used for resource cleanup (files, streams, etc.)
    // Default implementation does nothing
    function close(): void;
}
