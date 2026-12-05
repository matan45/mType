// Map<K,V> - Collection of key-value pairs
// Each key maps to at most one value (no duplicate keys)

import * from "../Iterator.mt";
import * from "../Iterable.mt";
import * from "List.mt";
import * from "MapEntry.mt";
import * from "../functional/Function.mt";
import * from "../functional/BiFunction.mt";
import * from "../functional/BinaryOperator.mt";
import * from "../functional/BiConsumer.mt";

interface Map<K,V> extends Iterable<K> {
    // ===== Core operations =====

    // Associates the specified value with the specified key
    // Returns the previous value associated with the key, or null
    function put(K key, V value): V;

    // Returns the value to which the specified key is mapped
    // Returns null if the key is not present
    function get(K key): V;

    // Removes the mapping for a key
    // Returns true if the key was present
    function remove(K key): bool;

    // Returns true if this map contains a mapping for the specified key
    function containsKey(K key): bool;

    // Returns true if this map maps one or more keys to the specified value
    function containsValue(V value): bool;

    // ===== Bulk operations =====

    // Removes all mappings from this map
    function clear(): void;

    // Copies all mappings from the specified map to this map
    function putAll(Map<K,V> other): void;

    // ===== View operations =====

    // Returns an array containing all keys in this map
    function getKeys(): K[];

    // Returns an array containing all values in this map
    function getValues(): V[];

    // ===== Query operations =====

    // Returns the number of key-value mappings in this map
    function size(): int;

    // Returns true if this map contains no key-value mappings.
    // Deprecated alias of isEmpty() (MYT-575); removed by MYT-583.
    function empty(): bool;

    // Returns true if this map contains no key-value mappings (MYT-575)
    function isEmpty(): bool;

    // ===== MYT-575: Java/C#-style map operations =====
    // Written once in AbstractMap through get/put/containsKey/remove/getKeys/
    // getValues/size, so they behave the same on store-backed maps.
    // get() and put() keep returning V (null when absent), as in Java; see the
    // open decision on MYT-575.

    // The value for key, or fallback when the key is absent
    function getOrDefault(K key, V fallback): V;

    // Stores value only when key is absent (or mapped to null); returns the
    // value that was there, or null if there was none
    function putIfAbsent(K key, V value): V?;

    // When key is absent (or mapped to null), stores mapping(key) unless it is
    // null; returns the value now mapped. mapping runs at most once, and only
    // when the key is absent.
    function computeIfAbsent(K key, Function<K, V> mapping): V;

    // When key is present with a non-null value, stores remap(key, old), or
    // removes the key when remap returns null; returns the new value or null
    function computeIfPresent(K key, BiFunction<K, V, V> remap): V?;

    // Stores value when key is absent (or mapped to null), otherwise
    // remap(old, value) (removing the key if that is null); returns the
    // value now mapped
    function merge(K key, V value, BinaryOperator<V> remap): V;

    // Calls action(key, value) for every entry
    function forEachEntry(BiConsumer<K, V> action): void;

    // Snapshots: later changes to the map do not change these lists
    function keys(): List<K>;
    function values(): List<V>;
    function entries(): List<MapEntry<K, V>>;

    // ===== Object methods =====
    // Declared here so they resolve on Map-typed receivers (AbstractMap
    // implements them for the library maps, MYT-573).

    // Returns a hash code value for this map
    function hashCode(): int;

    // The same keys mapped to equal values
    function equals(Object other): bool;

    // "{k=v, k2=v2}"
    function toString(): string;
}
