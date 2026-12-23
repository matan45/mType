// LinkedHashMap<K,V> - a hash map that iterates in insertion order (MYT-585).
//
// Layout: `index` maps each key to its slot in the insertion-ordered arrays
// `orderKeys` / `orderValues`. Slots [0, used) have been handed out in
// insertion order; a removed entry leaves a hole (key null) until `compact()`
// squeezes the holes out, keeping the order. `count` is the number of live
// entries. Keys are never null (IllegalArgumentException, as HashMap), so a
// null key marks a hole unambiguously. Values may be null.
//
// Order rules (as Java's LinkedHashMap in insertion-order mode):
//   * put of a new key appends it; put of an existing key keeps its position;
//   * remove then put of the same key moves it to the end;
//   * iteration, getKeys/getValues/toArray, keys/values/entries, stream and
//     toString all follow that order, across removals and growth.
//
// Cost: get/put/containsKey/remove are one lookup in `index` (a HashMap, so a
// primitive key runs on the native store) plus an array access. The map is
// pure .mt: the native store attaches to the class named HashMap only
// (vm/runtime/utils/NativeStoreAttacher.cpp), never to this one.
//
// Holes cost iteration time; compact() runs when more than half of the used
// slots are holes, so iteration stays O(size).
//
// No cyclic links between entries: JSON serialises a LinkedHashMap as a plain
// object (index, order arrays, counters) and deserialises it back to an equal
// map with the same order (collections/pass/linkedHashMapJson.mt).
//
// BASE (MYT-573): AbstractMap provides equals (any Map with the same mappings,
// so a LinkedHashMap equals a HashMap with the same content), hashCode,
// toString, putAll, containsValue and the MYT-575 operations.
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/collections/AbstractMap.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/iterators/ArrayIteratorHelper.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/StreamImpl.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

class LinkedHashMap<K,V> extends AbstractMap<K,V> implements Map<K,V> {
    HashMap<K, Int> index;
    K[] orderKeys;
    V[] orderValues;
    int used;
    int count;

    public constructor() {
        this.index = new HashMap<K, Int>();
        this.orderKeys = new K[16];
        this.orderValues = new V[16];
        this.used = 0;
        this.count = 0;
    }

    // Associates value with key; returns the previous value, or null. A new
    // key goes to the end of the order, an existing key keeps its place.
    @Override
    public function put(K key, V value): V {
        if (key == null) {
            throw new IllegalArgumentException("LinkedHashMap.put: key cannot be null");
        }
        Int slot = this.index.get(key);
        if (slot != null) {
            int at = slot.getValue();
            V previous = this.orderValues[at];
            this.orderValues[at] = value;
            return previous;
        }
        if (this.used >= this.orderKeys.length) {
            this.makeRoom();
        }
        this.orderKeys[this.used] = key;
        this.orderValues[this.used] = value;
        this.index.put(key, new Int(this.used));
        this.used = this.used + 1;
        this.count = this.count + 1;
        return null;
    }

    @Override
    public function get(K key): V {
        if (key == null) {
            throw new IllegalArgumentException("LinkedHashMap.get: key cannot be null");
        }
        Int slot = this.index.get(key);
        if (slot == null) {
            return null;
        }
        return this.orderValues[slot.getValue()];
    }

    @Override
    public function containsKey(K key): bool {
        if (key == null) {
            throw new IllegalArgumentException("LinkedHashMap.containsKey: key cannot be null");
        }
        return this.index.containsKey(key);
    }

    // Removes the mapping; a later put of the key appends it at the end.
    @Override
    public function remove(K key): bool {
        if (key == null) {
            throw new IllegalArgumentException("LinkedHashMap.remove: key cannot be null");
        }
        Int slot = this.index.get(key);
        if (slot == null) {
            return false;
        }
        int at = slot.getValue();
        this.orderKeys[at] = null;
        this.orderValues[at] = null;
        this.index.remove(key);
        this.count = this.count - 1;
        if (this.used > 16 && this.count * 2 < this.used) {
            this.compact();
        }
        return true;
    }

    @Override
    public function size(): int {
        return this.count;
    }

    @Override
    public function clear(): void {
        this.index.clear();
        this.orderKeys = new K[16];
        this.orderValues = new V[16];
        this.used = 0;
        this.count = 0;
    }

    // Keys in insertion order.
    @Override
    public function getKeys(): K[] {
        K[] result = new K[this.count];
        int n = 0;
        for (int i = 0; i < this.used; i++) {
            if (this.orderKeys[i] != null) {
                result[n] = this.orderKeys[i];
                n = n + 1;
            }
        }
        return result;
    }

    // Values in the order of their keys.
    @Override
    public function getValues(): V[] {
        V[] result = new V[this.count];
        int n = 0;
        for (int i = 0; i < this.used; i++) {
            if (this.orderKeys[i] != null) {
                result[n] = this.orderValues[i];
                n = n + 1;
            }
        }
        return result;
    }

    @Override
    public function toArray(): K[] {
        return this.getKeys();
    }

    // Over a snapshot of the keys, in insertion order.
    @Override
    public function iterator(): Iterator<K> {
        return new ArrayIteratorHelper<K>(this.getKeys());
    }

    public function stream(): Stream<K> {
        return new StreamImpl<K>(this.iterator());
    }

    // Grows the order arrays, or squeezes out holes when at least a quarter
    // of the used slots are holes (growth would then mostly copy holes).
    private function makeRoom(): void {
        if (this.count * 4 <= this.used * 3) {
            this.compact();
            return;
        }
        int newLength = this.orderKeys.length * 2;
        K[] keys = new K[newLength];
        V[] values = new V[newLength];
        for (int i = 0; i < this.used; i++) {
            keys[i] = this.orderKeys[i];
            values[i] = this.orderValues[i];
        }
        this.orderKeys = keys;
        this.orderValues = values;
    }

    // Moves the live entries to the front, in order, and re-points the index.
    private function compact(): void {
        int n = 0;
        for (int i = 0; i < this.used; i++) {
            K key = this.orderKeys[i];
            if (key != null) {
                if (n != i) {
                    this.orderKeys[n] = key;
                    this.orderValues[n] = this.orderValues[i];
                    this.index.put(key, new Int(n));
                }
                n = n + 1;
            }
        }
        for (int i = n; i < this.used; i++) {
            this.orderKeys[i] = null;
            this.orderValues[i] = null;
        }
        this.used = n;
    }
}
