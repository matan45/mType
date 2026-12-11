// ArrayIteratorHelper<T> - iterator over a runtime array.
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::arrayIteratorHelper). Rename here and there together, or the
// stdlibContractNames test in CollectionsTestSuite fails.
//   class: ArrayIteratorHelper   fields: array, index   one-argument constructor
//   methods: hasNext/0, next/0, close/0
//   Used by GET_ITERATOR on a runtime array (ObjectExecutor_Iteration.cpp,
//   JitHelpers_Iterators.cpp); source-level array for-each compiles to an index
//   loop and never needs it. lib/stream/StreamImpl.mt imports this file, so every
//   script that imports a collection or a stream registers the class.
//   Moved out of StreamImpl.mt by MYT-572; the names did not change.

import * from "../Iterator.mt";
import * from "../exceptions/NoSuchElementException.mt";

class ArrayIteratorHelper<T> implements Iterator<T> {
    private T[] array;
    private int index;

    constructor(T[] array) {
        this.array = array;
        this.index = 0;
    }

    public function hasNext(): bool {
        return this.index < this.array.length;
    }

    public function next(): T {
        if (this.index >= this.array.length) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        T element = this.array[this.index];
        this.index = this.index + 1;
        return element;
    }

    public function close(): void {
        // Nothing to close for array iterator
    }
}
