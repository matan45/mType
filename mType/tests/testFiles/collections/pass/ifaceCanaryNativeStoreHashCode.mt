// MYT-566, was the canary of MYT-614 (item 5): a HashMap/HashSet backed by the
// native store (Int/Float/Bool/String keys, or an int-only key class with
// synthesized equals/hashCode such as CellKey) always hashed to 0. hashCode is
// not among the methods the store intercepts, and the HashMap.mt / HashSet.mt
// bodies looped over script arrays the store leaves empty; they now read
// through getKeys() / getValues() / toArray().
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";

// Int fields only, equals/hashCode synthesized: runs on the native shape store.
class CellKey {
    int row;
    int col;

    constructor(int row, int col) {
        this.row = row;
        this.col = col;
    }
}

function main(): void {
    HashSet<Int> s1 = new HashSet<Int>();
    s1.add(new Int(1));
    s1.add(new Int(2));
    HashSet<Int> s2 = new HashSet<Int>();
    s2.add(new Int(5));
    HashSet<Int> empty = new HashSet<Int>();
    print("HashSet<Int> different contents hash differently: " + (s1.hashCode() != s2.hashCode()));
    print("HashSet<Int> non-empty hashes unlike empty: " + (s2.hashCode() != empty.hashCode()));

    HashMap<Int, Int> m1 = new HashMap<Int, Int>();
    m1.put(new Int(1), new Int(10));
    HashMap<Int, Int> m2 = new HashMap<Int, Int>();
    m2.put(new Int(2), new Int(20));
    print("HashMap<Int, Int> different contents hash differently: " + (m1.hashCode() != m2.hashCode()));

    HashSet<CellKey> c1 = new HashSet<CellKey>();
    c1.add(new CellKey(1, 2));
    HashSet<CellKey> c2 = new HashSet<CellKey>();
    c2.add(new CellKey(3, 4));
    print("HashSet<CellKey> different contents hash differently: " + (c1.hashCode() != c2.hashCode()));

    HashMap<CellKey, Int> k1 = new HashMap<CellKey, Int>();
    k1.put(new CellKey(1, 2), new Int(12));
    HashMap<CellKey, Int> k2 = new HashMap<CellKey, Int>();
    k2.put(new CellKey(3, 4), new Int(34));
    print("HashMap<CellKey, Int> different contents hash differently: " + (k1.hashCode() != k2.hashCode()));
}
main();

// Expected output:
// HashSet<Int> different contents hash differently: true
// HashSet<Int> non-empty hashes unlike empty: true
// HashMap<Int, Int> different contents hash differently: true
// HashSet<CellKey> different contents hash differently: true
// HashMap<CellKey, Int> different contents hash differently: true
