// MYT-573: AbstractMap.toString() prints "{k=v, k2=v2}" in getKeys() order and
// "{}" when empty, for store-backed (Int, String keys) and script-backed
// (user-class keys) maps alike. A null value prints as null (MapEntry.toString
// would throw on it).
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Key {
    int id;
    constructor(int id) { this.id = id; }
    public function hashCode(): int { return this.id; }
    public function equals(Key other): bool { return this.id == other.id; }
    public function toString(): string { return "K" + this.id; }
}

HashMap<Int, String> byInt = new HashMap<Int, String>();
print("empty: " + byInt.toString());
byInt.put(new Int(7), new String("seven"));
print("int key: " + byInt.toString());

HashMap<String, Int> byString = new HashMap<String, Int>();
byString.put(new String("x"), new Int(1));
Map<String, Int> asMap = byString;
print("via Map: " + asMap.toString());

HashMap<Key, Int> byKey = new HashMap<Key, Int>();
byKey.put(new Key(3), new Int(30));
print("user key: " + byKey);

HashMap<Key, String?> withNull = new HashMap<Key, String?>();
Map<Key, String?> nullable = withNull;
nullable.put(new Key(1), null);
print("null value: " + withNull.toString());

// Expected output:
// empty: {}
// int key: {7=seven}
// via Map: {x=1}
// user key: {K3=30}
// null value: {K1=null}
