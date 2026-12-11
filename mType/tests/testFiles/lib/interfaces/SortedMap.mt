// SortedMap<K,V> - a Map that keeps its keys sorted and answers "nearest key"
// questions (MYT-587). Iteration, getKeys/getValues, keys/values/entries and
// stream run in key order. Implemented by TreeMap.

import * from "Map.mt";

interface SortedMap<K, V> extends Map<K, V> {
    // The smallest / largest key. NoSuchElementException when the map is empty.
    function firstKey(): K;
    function lastKey(): K;

    // The greatest key <= key / the least key >= key, or null when none.
    function floorKey(K key): K?;
    function ceilingKey(K key): K?;

    // The greatest key < key / the least key > key, or null when none.
    function lowerKey(K key): K?;
    function higherKey(K key): K?;
}
