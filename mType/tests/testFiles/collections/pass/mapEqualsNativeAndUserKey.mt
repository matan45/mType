// MYT-573: AbstractMap.equals - two maps are equal when they hold the same keys
// mapped to equal values, whatever the insertion order and whether the map is
// store-backed (Int, String keys) or script-backed (user-class keys).
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Key {
    int id;
    constructor(int id) { this.id = id; }
    public function hashCode(): int { return this.id % 3; }
    public function equals(Key other): bool { return this.id == other.id; }
}

HashMap<Int, String> n1 = new HashMap<Int, String>();
HashMap<Int, String> n2 = new HashMap<Int, String>();
n1.put(new Int(1), new String("a")); n1.put(new Int(2), new String("b"));
n2.put(new Int(2), new String("b")); n2.put(new Int(1), new String("a"));
print("native equal: " + n1.equals(n2) + ", hashes equal: " + (n1.hashCode() == n2.hashCode()));
n2.put(new Int(2), new String("B"));
print("native value differs: " + n1.equals(n2));

HashMap<String, Int> s1 = new HashMap<String, Int>();
HashMap<String, Int> s2 = new HashMap<String, Int>();
s1.put(new String("k"), new Int(1));
s2.put(new String("k"), new Int(1));
Map<String, Int> m1 = s1;
Map<String, Int> m2 = s2;
print("string keys via Map: " + m1.equals(m2));
s2.put(new String("other"), new Int(2));
print("string keys, extra key: " + m1.equals(m2));

HashMap<Key, Int> u1 = new HashMap<Key, Int>();
HashMap<Key, Int> u2 = new HashMap<Key, Int>();
for (int i = 0; i < 6; i++) {
    u1.put(new Key(i), new Int(i * i));
    u2.put(new Key(5 - i), new Int((5 - i) * (5 - i)));
}
print("user keys (colliding hashes): " + u1.equals(u2) + ", hashes equal: " + (u1.hashCode() == u2.hashCode()));
u2.remove(new Key(0));
u2.put(new Key(9), new Int(0));
print("same size, other key: " + u1.equals(u2));

ArrayList<Int> list = new ArrayList<Int>();
print("map equals list: " + n1.equals(list));

// Expected output:
// native equal: true, hashes equal: true
// native value differs: false
// string keys via Map: true
// string keys, extra key: false
// user keys (colliding hashes): true, hashes equal: true
// same size, other key: false
// map equals list: false
