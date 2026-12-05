// MYT-575: getOrDefault returns the mapped value, or the fallback when the key
// is absent - on Int keys (native store), String keys (native store) and
// user-class keys (HashMap.mt body), through a Map-typed receiver.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Key {
    int id;
    constructor(int id) { this.id = id; }
    public function hashCode(): int { return this.id; }
    public function equals(Key other): bool { return this.id == other.id; }
}

Map<Int, Int> byInt = new HashMap<Int, Int>();
byInt.put(new Int(1), new Int(10));
print("Int key present: " + byInt.getOrDefault(new Int(1), new Int(-1)).getValue());
print("Int key absent: " + byInt.getOrDefault(new Int(2), new Int(-1)).getValue());

Map<String, Int> byString = new HashMap<String, Int>();
byString.put(new String("a"), new Int(5));
print("String key present: " + byString.getOrDefault(new String("a"), new Int(0)).getValue());
print("String key absent: " + byString.getOrDefault(new String("b"), new Int(0)).getValue());

HashMap<Key, String> byKey = new HashMap<Key, String>();
byKey.put(new Key(3), new String("three"));
print("user key present: " + byKey.getOrDefault(new Key(3), new String("none")));
print("user key absent: " + byKey.getOrDefault(new Key(4), new String("none")));
print("isEmpty: " + byKey.isEmpty() + " " + new HashMap<Int, Int>().isEmpty());

// Expected output:
// Int key present: 10
// Int key absent: -1
// String key present: 5
// String key absent: 0
// user key present: three
// user key absent: none
// isEmpty: false true
