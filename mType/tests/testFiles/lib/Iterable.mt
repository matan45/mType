// Iterable<T> - Base interface for all iterable collections
// Provides support for enhanced for-loop syntax: for (T item : collection)
// All collections that can be iterated must implement this interface
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::iterable). Rename here and there together, or the
// stdlibContractNames test in CollectionsTestSuite fails.
//   interface: Iterable   methods: iterator/0 (GET_ITERATOR), toArray/0
//   (a for-each over `x.toArray()` compiles to an index loop; a call of that
//   name whose return type is known not to be an array does not, MYT-619)

import { Iterator } from "Iterator.mt";

interface Iterable<T> {
    // Returns an iterator over elements of type T
    // This enables enhanced for-loop syntax: for (T item : collection)
    function iterator(): Iterator<T>;

    // Convert to array for backward compatibility
    // Legacy iteration: for (T item : collection.toArray())
    function toArray(): T[];
}
