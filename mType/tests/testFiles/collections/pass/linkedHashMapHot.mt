// MYT-585 hot variant: 3000 rounds of put / get / re-put / remove on a
// LinkedHashMap<Int, Int> (native-store index) and a LinkedHashMap with a
// user-class key (script index) through Map<K, V> receivers, so the inline
// caches and the JIT see every path, including compaction.
import * from "../../lib/collections/LinkedHashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/primitives/Int.mt";

class Key {
    int id;
    constructor(int id) { this.id = id; }
    public function hashCode(): int { return this.id % 17; }
    public function equals(Key other): bool { return this.id == other.id; }
}

Map<Int, Int> m = new LinkedHashMap<Int, Int>();
Map<Key, Int> u = new LinkedHashMap<Key, Int>();
int checksum = 0;
for (int i = 0; i < 3000; i = i + 1) {
    m.put(i % 400, i);
    u.put(new Key(i % 150), i);
    if (i % 4 == 0) { m.remove((i / 4) % 400); }
    if (i % 5 == 0) { u.remove(new Key((i / 5) % 150)); }
    Int got = m.get((i * 7) % 400);
    if (got != null) { checksum = checksum + got.getValue(); }
}
Int[] keys = m.getKeys();
print("sizes " + m.size() + " " + u.size() + " checksum " + checksum + " first key " + keys[0] + " last key " + keys[keys.length - 1]);

// Expected output:
// sizes 317 150 checksum 3476995 first key 350 last key 266
