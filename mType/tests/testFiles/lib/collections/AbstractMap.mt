// AbstractMap<K,V> - behaviour shared by the maps, written once (MYT-573).
// Follows the rules in AbstractCollection.mt: no fields, and bodies call only
// public Map methods (getKeys, getValues, get, put, containsKey, size), which
// the native hash store answers on store-backed maps (MYT-570).
//
// Provides putAll, containsValue, equals (same keys with equal values),
// hashCode (sum of key hashes plus sum of value hashes, consistent with equals)
// and toString ("{k=v, k2=v2}"; a null value prints as null).
//
// MYT-575 adds the Java/C#-style operations (getOrDefault, putIfAbsent,
// computeIfAbsent, computeIfPresent, merge, forEachEntry) and the snapshot
// views keys() / values() / entries(), which return ArrayLists. Importing
// ArrayList adds no cycle: no list imports a map.
//
// Extended by: HashMap.
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/MapEntry.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/functional/BiFunction.mt";
import * from "../../lib/functional/BiConsumer.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

abstract class AbstractMap<K,V> implements Map<K,V> {
    // ===== Primitives every concrete map provides =====
    public abstract function put(K key, V value): V;
    public abstract function get(K key): V;
    public abstract function remove(K key): bool;
    public abstract function containsKey(K key): bool;
    public abstract function clear(): void;
    public abstract function getKeys(): K[];
    public abstract function getValues(): V[];
    public abstract function size(): int;
    public abstract function iterator(): Iterator<K>;
    public abstract function toArray(): K[];

    // ===== Written once =====

    public function isEmpty(): bool {
        return this.size() == 0;
    }

    public function getOrDefault(K key, V fallback): V {
        if (this.containsKey(key)) {
            return this.get(key);
        }
        return fallback;
    }

    public function putIfAbsent(K key, V value): V? {
        if (this.containsKey(key)) {
            V existing = this.get(key);
            if (existing != null) {
                return existing;
            }
        }
        this.put(key, value);
        return null;
    }

    public function computeIfAbsent(K key, Function<K, V> mapping): V {
        if (mapping == null) {
            throw new IllegalArgumentException("Map.computeIfAbsent: mapping cannot be null");
        }
        if (this.containsKey(key)) {
            V existing = this.get(key);
            if (existing != null) {
                return existing;
            }
        }
        V created = mapping.apply(key);
        if (created != null) {
            this.put(key, created);
        }
        return created;
    }

    public function computeIfPresent(K key, BiFunction<K, V, V?> remap): V? {
        if (remap == null) {
            throw new IllegalArgumentException("Map.computeIfPresent: remap cannot be null");
        }
        if (!this.containsKey(key)) {
            return null;
        }
        V old = this.get(key);
        if (old == null) {
            return null;
        }
        V? updated = remap.apply(key, old);
        if (updated == null) {
            this.remove(key);
            return null;
        }
        this.put(key, updated);
        return updated;
    }

    public function merge(K key, V value, BiFunction<V, V, V?> remap): V? {
        if (remap == null) {
            throw new IllegalArgumentException("Map.merge: remap cannot be null");
        }
        if (value == null) {
            throw new IllegalArgumentException("Map.merge: value cannot be null");
        }
        if (this.containsKey(key)) {
            V old = this.get(key);
            if (old != null) {
                V? merged = remap.apply(old, value);
                if (merged == null) {
                    this.remove(key);
                    return null;
                }
                this.put(key, merged);
                return merged;
            }
        }
        this.put(key, value);
        return value;
    }

    // Calls action(key, value) for a snapshot of the entries, in getKeys() order.
    public function forEachEntry(BiConsumer<K, V> action): void {
        if (action == null) {
            throw new IllegalArgumentException("Map.forEachEntry: action cannot be null");
        }
        K[] entryKeys = this.getKeys();
        V[] entryValues = this.getValues();
        for (int i = 0; i < entryKeys.length; i++) {
            action.accept(entryKeys[i], entryValues[i]);
        }
    }

    // Snapshot of the keys, in getKeys() order.
    public function keys(): List<K> {
        ArrayList<K> out = new ArrayList<K>();
        out.addAll(this.getKeys());
        return out;
    }

    // Snapshot of the values, in getKeys() order. Lists reject null, so a map
    // holding a null value throws IllegalArgumentException here.
    public function values(): List<V> {
        ArrayList<V> out = new ArrayList<V>();
        out.addAll(this.getValues());
        return out;
    }

    // Snapshot of the entries, in getKeys() order.
    public function entries(): List<MapEntry<K, V>> {
        K[] entryKeys = this.getKeys();
        V[] entryValues = this.getValues();
        ArrayList<MapEntry<K, V>> out = new ArrayList<MapEntry<K, V>>();
        for (int i = 0; i < entryKeys.length; i++) {
            out.add(new MapEntry<K, V>(entryKeys[i], entryValues[i]));
        }
        return out;
    }

    // Copies every mapping of `other` into this map.
    public function putAll(Map<K,V> other): void {
        K[] otherKeys = other.getKeys();
        for (K key : otherKeys) {
            this.put(key, other.get(key));
        }
    }

    // Compares with V.equals, which honours a hand-written equals whatever the
    // key type. A null value matches only a stored null.
    public function containsValue(V value): bool {
        V[] storedValues = this.getValues();
        for (V v : storedValues) {
            if (v == null) {
                if (value == null) {
                    return true;
                }
            } else if (value != null && v.equals(value)) {
                return true;
            }
        }
        return false;
    }

    // Sum of the key hashes plus the sum of the value hashes. Independent of the
    // order of the entries, so equal maps hash alike.
    @Override
    public function hashCode(): int {
        int hash = 0;
        K[] entryKeys = this.getKeys();
        for (K key : entryKeys) {
            hash = hash + hashCode(key);
        }
        V[] entryValues = this.getValues();
        for (V value : entryValues) {
            hash = hash + hashCode(value);
        }
        return hash;
    }

    // Equal to any Map with the same keys mapped to equal values.
    @Override
    public function equals(Object other): bool {
        if (other == null || !(other isClassOf Map)) {
            return false;
        }
        // Raw: a map with other type arguments can be equal too.
        Map<K,V> that = (Map) other;
        if (that.size() != this.size()) {
            return false;
        }
        K[] mine = this.getKeys();
        for (K key : mine) {
            if (!that.containsKey(key)) {
                return false;
            }
            V a = this.get(key);
            V b = that.get(key);
            if (a == null) {
                if (b != null) {
                    return false;
                }
            } else if (b == null || !a.equals(b)) {
                return false;
            }
        }
        return true;
    }

    // "{k=v, k2=v2}" in the order of getKeys(); "{}" when empty.
    @Override
    public function toString(): string {
        K[] entryKeys = this.getKeys();
        V[] entryValues = this.getValues();
        string out = "{";
        for (int i = 0; i < entryKeys.length; i++) {
            if (i > 0) {
                out = out + ", ";
            }
            V value = entryValues[i];
            string shown = "null";
            if (value != null) {
                shown = value.toString();
            }
            out = out + entryKeys[i].toString() + "=" + shown;
        }
        return out + "}";
    }
}
