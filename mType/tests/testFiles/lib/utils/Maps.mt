// Maps (MYT-588): factories for Map<K,V>:
//   Maps::ofEntries<String, Int>([Maps::entry<String, Int>("a", 1), ...])
//
// ofEntries / copyOf return UNMODIFIABLE maps over a private LinkedHashMap,
// so they iterate in the order of the entries (copyOf: of the source map's
// keys). ofEntries rejects a duplicate key with IllegalArgumentException (as
// Java's Map.ofEntries). unmodifiable(map) is a read-only VIEW.
//
// Imports collections; nothing in the library imports this file.
import * from "../collections/LinkedHashMap.mt";
import * from "../collections/UnmodifiableMap.mt";
import * from "../interfaces/Map.mt";
import * from "../interfaces/MapEntry.mt";
import * from "../exceptions/IllegalArgumentException.mt";

class Maps {
    // One entry, for ofEntries.
    public static function <K, V> entry(K key, V value): MapEntry<K, V> {
        return new MapEntry<K, V>(key, value);
    }

    public static function <K, V> ofEntries(MapEntry<K, V>[] entries): Map<K, V> {
        if (entries == null) {
            throw new IllegalArgumentException("Maps.ofEntries: entries cannot be null");
        }
        LinkedHashMap<K, V> copy = new LinkedHashMap<K, V>();
        for (MapEntry<K, V> e : entries) {
            if (copy.containsKey(e.getKey())) {
                throw new IllegalArgumentException("Maps.ofEntries: duplicate key " + e.getKey().toString());
            }
            copy.put(e.getKey(), e.getValue());
        }
        return new UnmodifiableMap<K, V>(copy);
    }

    public static function <K, V> copyOf(Map<K, V> map): Map<K, V> {
        if (map == null) {
            throw new IllegalArgumentException("Maps.copyOf: map cannot be null");
        }
        LinkedHashMap<K, V> copy = new LinkedHashMap<K, V>();
        K[] keys = map.getKeys();
        for (K key : keys) {
            copy.put(key, map.get(key));
        }
        return new UnmodifiableMap<K, V>(copy);
    }

    public static function <K, V> unmodifiable(Map<K, V> map): Map<K, V> {
        if (map == null) {
            throw new IllegalArgumentException("Maps.unmodifiable: map cannot be null");
        }
        return new UnmodifiableMap<K, V>(map);
    }
}
