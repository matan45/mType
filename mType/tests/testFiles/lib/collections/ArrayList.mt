// ArrayList<T> - Dynamic resizable list implementation
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::arrayList). Rename here and there together, or the
// stdlibContractNames test in CollectionsTestSuite fails.
//   class: ArrayList   type parameters: T
//   fields: data, count (for-each fast path), capacity (JSON)
//
// FAIL-LOUD CONTRACT (MYT-571): a null element throws IllegalArgumentException,
// an index out of range throws IndexOutOfBoundsException, and first()/last() on
// an empty list throw NoSuchElementException. Nothing is printed. A null element
// reaches the list only through an interface-typed receiver; a class receiver
// rejects null at compile time (MT-E2007).
//
// BASE (MYT-573): AbstractList provides equals, hashCode, toString and addAll;
// contains, indexOf and lastIndexOf stay here as array-indexed overrides.
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/collections/AbstractList.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/iterators/ListIterator.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/StreamImpl.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/functional/Predicate.mt";
import * from "../../lib/utils/SortUtils.mt";

class ArrayList<T> extends AbstractList<T> implements List<T> {
    T[] data;
    int capacity;
    int count;

    public constructor() {
        this.capacity = 10;
        this.data = new T[this.capacity];
        this.count = 0;
    }

    // Starts with room for initialCapacity elements (MYT-574); 0 is allowed.
    public constructor(int initialCapacity) {
        if (initialCapacity < 0) {
            throw new IllegalArgumentException("ArrayList: initial capacity must not be negative, was " + initialCapacity);
        }
        this.capacity = initialCapacity;
        this.data = new T[this.capacity];
        this.count = 0;
    }

    @Override
    public function add(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("ArrayList.add: element cannot be null");
        }

        if (this.count >= this.capacity) {
            this.resize();
        }
        this.data[this.count] = item;
        this.count++;
        return true;
    }

    @Override
    public function get(int index): T {
        if (index < 0 || index >= this.count) {
            throw new IndexOutOfBoundsException("Index " + index + " out of bounds for size " + this.count);
        }
        return this.data[index];
    }

    @Override
    public function set(int index, T item): void {
        if (index < 0 || index >= this.count) {
            throw new IndexOutOfBoundsException("Index " + index + " out of bounds for size " + this.count);
        }
        if (item == null) {
            throw new IllegalArgumentException("ArrayList.set: element cannot be null");
        }
        this.data[index] = item;
    }

    @Override
    public function contains(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("ArrayList.contains: element cannot be null");
        }

        for (int i = 0; i < this.count; i++) {
            if (this.data[i] != null && this.data[i].equals(item)) {
                return true;
            }
        }
        return false;
    }

    @Override
    public function size(): int {
        return this.count;
    }

    // Vacated slots are cleared so the list does not keep removed elements alive.
    @Override
    public function clear(): void {
        for (int i = 0; i < this.count; i++) {
            this.data[i] = null;
        }
        this.count = 0;
    }

    // Removes and returns the element at index (MYT-583: was bool).
    @Override
    public function removeAt(int index): T {
        if (index < 0 || index >= this.count) {
            throw new IndexOutOfBoundsException("Index " + index + " out of bounds for size " + this.count);
        }

        T removed = this.data[index];
        for (int i = index; i < this.count - 1; i++) {
            this.data[i] = this.data[i + 1];
        }
        this.count--;
        this.data[this.count] = null;
        return removed;
    }

    @Override
    public function remove(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("ArrayList.remove: element cannot be null");
        }

        for (int i = 0; i < this.count; i++) {
            if (this.data[i] != null && this.data[i].equals(item)) {
                this.removeAt(i);
                return true;
            }
        }
        return false;
    }

    @Override
    public function first(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("ArrayList.first: list is empty");
        }
        return this.data[0];
    }

    @Override
    public function last(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("ArrayList.last: list is empty");
        }
        return this.data[this.count - 1];
    }

    @Override
    public function toArray(): T[] {
        T[] result = new T[this.count];
        for (int i = 0; i < this.count; i++) {
            result[i] = this.data[i];
        }
        return result;
    }

    @Override
    public function iterator(): Iterator<T> {
        return new ListIterator<T>(this.data, this.count);
    }

    @Override
    public function indexOf(T item): int {
        if (item == null) {
            throw new IllegalArgumentException("ArrayList.indexOf: element cannot be null");
        }
        for (int i = 0; i < this.count; i++) {
            if (this.data[i] != null && this.data[i].equals(item)) {
                return i;
            }
        }
        return -1;
    }

    @Override
    public function lastIndexOf(T item): int {
        if (item == null) {
            throw new IllegalArgumentException("ArrayList.lastIndexOf: element cannot be null");
        }
        for (int i = this.count - 1; i >= 0; i = i - 1) {
            if (this.data[i] != null && this.data[i].equals(item)) {
                return i;
            }
        }
        return -1;
    }

    @Override
    public function reverse(): void {
        int left = 0;
        int right = this.count - 1;
        while (left < right) {
            T temp = this.data[left];
            this.data[left] = this.data[right];
            this.data[right] = temp;
            left = left + 1;
            right = right - 1;
        }
    }

    // Inserts at index, shifting later elements right; index == size() appends.
    @Override
    public function add(int index, T item): void {
        if (index < 0 || index > this.count) {
            throw new IndexOutOfBoundsException("Index " + index + " out of bounds for size " + this.count);
        }
        if (item == null) {
            throw new IllegalArgumentException("ArrayList.add: element cannot be null");
        }
        if (this.count >= this.capacity) {
            this.resize();
        }
        for (int i = this.count; i > index; i = i - 1) {
            this.data[i] = this.data[i - 1];
        }
        this.data[index] = item;
        this.count++;
    }

    // In place, in two passes: the filter sees every element before anything
    // moves, so a throwing filter leaves the list unchanged and no element is
    // skipped after a removed one.
    @Override
    public function removeIf(Predicate<T> filter): bool {
        if (filter == null) {
            throw new IllegalArgumentException("Collection.removeIf: filter cannot be null");
        }
        bool[] drop = new bool[this.count];
        bool any = false;
        for (int i = 0; i < this.count; i++) {
            if (filter.test(this.data[i])) {
                drop[i] = true;
                any = true;
            }
        }
        if (!any) {
            return false;
        }
        int write = 0;
        for (int read = 0; read < this.count; read++) {
            if (!drop[read]) {
                this.data[write] = this.data[read];
                write++;
            }
        }
        for (int i = write; i < this.count; i++) {
            this.data[i] = null;
        }
        this.count = write;
        return true;
    }

    // For subList in AbstractList (see AbstractList.newEmptyList).
    @Override
    protected function newEmptyList(): List<T> {
        return new ArrayList<T>();
    }

    // Grows from any capacity, including 0: a list deserialised from an empty
    // JSON array has capacity 0 (MYT-571).
    function resize(): void {
        int newCapacity = this.capacity * 2;
        if (newCapacity < 4) {
            newCapacity = 4;
        }
        this.capacity = newCapacity;
        T[] newData = new T[this.capacity];
        for (int i = 0; i < this.count; i++) {
            newData[i] = this.data[i];
        }
        this.data = newData;
    }
}
