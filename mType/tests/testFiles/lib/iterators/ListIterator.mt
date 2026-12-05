// ListIterator<T> - Iterator for List<T> collections
// Provides efficient iteration over array-based lists
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::listIterator). Rename here and there together, or the
// stdlibContractNames test in CollectionsTestSuite fails.
//   class: ListIterator   fields: data, currentIndex, listSize (JIT iterator fast path)
//   methods: hasNext/0, next/0, close/0 (iterator protocol)

import * from "../Iterator.mt";
import * from "../exceptions/NoSuchElementException.mt";

class ListIterator<T> implements Iterator<T> {
    private T[] data;
    private int currentIndex;
    private int listSize;

    public constructor(T[] listData, int size) {
        this.data = listData;
        this.currentIndex = 0;
        this.listSize = size;
    }

    public function hasNext(): bool {
        return this.currentIndex < this.listSize;
    }

    public function next(): T {
        if (!this.hasNext()) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        T element = this.data[this.currentIndex];
        this.currentIndex = this.currentIndex + 1;
        return element;
    }

    public function close(): void {
        // No resources to clean up
    }
}
