// HashSet<T> - Open-addressing hash table with linear probing on flat 1D arrays
//
// HASH-TO-SLOT FORMULA: must match HashMap.mt exactly. See header in HashMap.mt
// for the list of native mirror sites that must be kept in sync.
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::hashSet). Rename here and there together, or the
// stdlibContractNames / stdlibContractNativeStoreAttached tests in CollectionsTestSuite fail.
//   class: HashSet   type parameters: T
//   fields: elements, hashes, capacity, count (native-store detection, JSON)
//
// NULL ELEMENTS (MYT-571): add/contains/remove with a null element throw
// IllegalArgumentException. The native store declines a null element
// (SpecializedCollectionStorage::CallOutcome::NULL_KEY), so the body below throws on
// store-backed sets too.
//
// STORE-BACKED SETS (MYT-570). A set whose T is Int, Float, Bool or String, or a plain
// class with 1-4 int fields and synthesized equals/hashCode, keeps its elements in a C++
// store, and the fields above stay empty. The store intercepts these methods by name and
// arity (StdlibContract.hpp hashSet::NATIVE_STORE_METHODS):
//     add/1, contains/1, remove/1, size/0, clear/0, toArray/0  (empty/0 was removed by MYT-583)
// An element the store cannot hold (an instance of a subclass of T) moves the elements
// into the fields above, and the set stays script-backed (NativeStoreCall::release).
// RULE: a method body may read the fields above only if the method is on that list.
// Exceptions: the constructors, and the private resize(), which only add() calls.
// Every other method (iterator, and hashCode, equals, toString, the set algebra and
// addAll inherited from AbstractSet / AbstractCollection, MYT-573) runs its body on
// store-backed sets too, so it must go through the accessors (this.toArray(),
// this.contains()), never this.elements. A renamed intercepted method would run its body
// against the empty fields. The "MYT-570 Store-Backed Bodies Read Through Accessors"
// test in CollectionsTestSuite enforces the rule.

import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/collections/AbstractSet.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/iterators/HashSetIterator.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/StreamImpl.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

// Storage layout: 2 parallel flat arrays of length `capacity` (power of 2).
// `elements[i] == null` marks an empty slot — terminates probe sequences.
// Null elements are forbidden by the public API, so this sentinel is unambiguous.
class HashSet<T> extends AbstractSet<T> implements Set<T> {
    T[] elements;
    int[] hashes;
    int capacity;
    int count;

    public constructor() {
        this.capacity = 32;
        this.elements = new T[this.capacity];
        this.hashes = new int[this.capacity];
        this.count = 0;
    }

    // Accepts any int; rounds up to the next power of two >= 4. Required
    // because the slot index uses `& (capacity - 1)` as its modulo.
    public constructor(int initialCapacity) {
        int cap = 4;
        while (cap < initialCapacity) {
            cap = cap * 2;
        }
        this.capacity = cap;
        this.elements = new T[this.capacity];
        this.hashes = new int[this.capacity];
        this.count = 0;
    }

    @Override
    public function add(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("HashSet.add: element cannot be null");
        }

        int rawHash = item.hashCode();
        int mask = this.capacity - 1;
        int idx = rawHash & mask;

        while (this.elements[idx] != null) {
            if (this.hashes[idx] == rawHash && this.elements[idx].equals(item)) {
                return false;
            }
            idx = (idx + 1) & mask;
        }

        this.elements[idx] = item;
        this.hashes[idx] = rawHash;
        this.count++;

        if (this.count > this.capacity * 3 / 4) {
            this.resize();
        }
        return true;
    }

    @Override
    public function contains(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("HashSet.contains: element cannot be null");
        }

        int rawHash = item.hashCode();
        int mask = this.capacity - 1;
        int idx = rawHash & mask;

        while (this.elements[idx] != null) {
            if (this.hashes[idx] == rawHash && this.elements[idx].equals(item)) {
                return true;
            }
            idx = (idx + 1) & mask;
        }
        return false;
    }

    @Override
    public function remove(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("HashSet.remove: element cannot be null");
        }

        int rawHash = item.hashCode();
        int mask = this.capacity - 1;
        int idx = rawHash & mask;

        while (this.elements[idx] != null) {
            if (this.hashes[idx] == rawHash && this.elements[idx].equals(item)) {
                // Knuth Algorithm 6.4R back-shift. See HashMap.remove() for the
                // full explanation. Two cursors: hole (only advances on shift)
                // and probe (always advances).
                int hole = idx;
                int probe = (hole + 1) & mask;
                while (this.elements[probe] != null) {
                    int hj = this.hashes[probe];
                    int kIdeal = hj & mask;

                    bool inRange = false;
                    if (hole < probe) {
                        inRange = (kIdeal > hole && kIdeal <= probe);
                    } else {
                        inRange = (kIdeal > hole || kIdeal <= probe);
                    }

                    if (!inRange) {
                        this.elements[hole] = this.elements[probe];
                        this.hashes[hole] = this.hashes[probe];
                        hole = probe;
                    }
                    probe = (probe + 1) & mask;
                }
                this.elements[hole] = null;
                this.count--;
                return true;
            }
            idx = (idx + 1) & mask;
        }
        return false;
    }

    @Override
    public function size(): int {
        return this.count;
    }

    @Override
    public function clear(): void {
        for (int i = 0; i < this.capacity; i++) {
            this.elements[i] = null;
        }
        this.count = 0;
    }

    @Override
    public function toArray(): T[] {
        T[] result = new T[this.count];
        int index = 0;
        for (int i = 0; i < this.capacity; i++) {
            if (this.elements[i] != null) {
                result[index] = this.elements[i];
                index++;
            }
        }
        return result;
    }

    @Override
    public function iterator(): Iterator<T> {
        return new HashSetIterator<T>(this.toArray());
    }

    // For the set algebra in AbstractSet (union, intersection, difference).
    @Override
    protected function newEmptySet(): Set<T> {
        return new HashSet<T>();
    }

    function resize(): void {
        T[] oldElements = this.elements;
        int[] oldHashes = this.hashes;
        int oldCapacity = this.capacity;

        this.capacity = this.capacity * 2;
        this.elements = new T[this.capacity];
        this.hashes = new int[this.capacity];
        this.count = 0;

        int mask = this.capacity - 1;
        for (int slot = 0; slot < oldCapacity; slot++) {
            T item = oldElements[slot];
            if (item != null) {
                int rawHash = oldHashes[slot];
                int idx = rawHash & mask;
                while (this.elements[idx] != null) {
                    idx = (idx + 1) & mask;
                }
                this.elements[idx] = item;
                this.hashes[idx] = rawHash;
                this.count++;
            }
        }
    }
}
