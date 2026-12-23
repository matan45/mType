// UnmodifiableMap<K,V> - a read-only view of a Map<K,V> (MYT-588).
//
// Reads delegate to the wrapped map, so a change made through the map itself
// shows through the view; keys() / values() / entries() are snapshots, as on
// every map. Every mutating method throws UnsupportedOperationException,
// whatever its arguments: also computeIfAbsent on a present key and merge,
// as Java's unmodifiable maps do. Built by Maps::unmodifiable, and by
// Maps::ofEntries / copyOf over a private copy.
//
// WRAPPER RULE: as UnmodifiableList.mt; no base class, every method of
// Map<K,V> and Iterable<K> declared here.
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/MapEntry.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/functional/BiFunction.mt";
import * from "../../lib/functional/BinaryOperator.mt";
import * from "../../lib/functional/BiConsumer.mt";
import * from "../../lib/exceptions/UnsupportedOperationException.mt";

class UnmodifiableMap<K,V> implements Map<K,V> {
    Map<K,V> inner;

    public constructor(Map<K,V> inner) {
        this.inner = inner;
    }

    // ===== Reads: delegated =====

    public function get(K key): V { return this.inner.get(key); }
    public function containsKey(K key): bool { return this.inner.containsKey(key); }
    public function containsValue(V value): bool { return this.inner.containsValue(value); }
    public function getKeys(): K[] { return this.inner.getKeys(); }
    public function getValues(): V[] { return this.inner.getValues(); }
    public function size(): int { return this.inner.size(); }
    public function isEmpty(): bool { return this.inner.isEmpty(); }
    public function getOrDefault(K key, V fallback): V { return this.inner.getOrDefault(key, fallback); }
    public function forEachEntry(BiConsumer<K, V> action): void { this.inner.forEachEntry(action); }
    public function keys(): List<K> { return this.inner.keys(); }
    public function values(): List<V> { return this.inner.values(); }
    public function entries(): List<MapEntry<K, V>> { return this.inner.entries(); }
    public function iterator(): Iterator<K> { return this.inner.iterator(); }
    public function toArray(): K[] { return this.inner.toArray(); }
    @Override
    public function hashCode(): int { return this.inner.hashCode(); }
    @Override
    public function equals(Object other): bool { return this.inner.equals(other); }
    @Override
    public function toString(): string { return this.inner.toString(); }

    // ===== Mutators: always throw =====

    public function put(K key, V value): V { throw this.refused("put"); }
    public function remove(K key): bool { throw this.refused("remove"); }
    public function clear(): void { throw this.refused("clear"); }
    public function putAll(Map<K,V> other): void { throw this.refused("putAll"); }
    public function putIfAbsent(K key, V value): V? { throw this.refused("putIfAbsent"); }
    public function computeIfAbsent(K key, Function<K, V> mapping): V { throw this.refused("computeIfAbsent"); }
    public function computeIfPresent(K key, BiFunction<K, V, V> remap): V? { throw this.refused("computeIfPresent"); }
    public function merge(K key, V value, BinaryOperator<V> remap): V { throw this.refused("merge"); }

    private function refused(string operation): UnsupportedOperationException {
        return new UnsupportedOperationException("UnmodifiableMap." + operation + ": the map is read-only");
    }
}
