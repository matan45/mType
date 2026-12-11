// MYT-571: a null key throws IllegalArgumentException for every key kind.
// Before MYT-571 the HashMap.mt bodies (GridKey, PinKey) printed an error and
// returned null/false, while the native store (Int, String, CellKey) returned
// null/false silently. Now the store declines a null key and the HashMap.mt
// body throws, so all five "== X ==" blocks print the same lines. Null keys
// reach the map through a Map<K, V> receiver (a class receiver rejects null at
// compile time, MT-E2007). The map is unchanged after each rejected call.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

class GridKey {
    int row;
    int col;
    constructor(int row, int col) { this.row = row; this.col = col; }
    public function hashCode(): int { return this.row * 31 + this.col; }
    public function equals(GridKey other): bool { return this.row == other.row && this.col == other.col; }
}

// Int fields only and no hand-written methods: synthesized equals/hashCode,
// so the map gets the native shape store.
class CellKey {
    int row;
    int col;
    constructor(int row, int col) { this.row = row; this.col = col; }
}

// A value class with no equals/hashCode uses the default Object methods.
value class PinKey {
    int row;
    int col;
    constructor(int row, int col) { this.row = row; this.col = col; }
}

function gridKeys(): GridKey[] {
    GridKey[] ks = [new GridKey(0, 0), new GridKey(0, 1), new GridKey(1, 0), new GridKey(1, 1),
                    new GridKey(2, 0), new GridKey(2, 1), new GridKey(9, 9)];
    return ks;
}

function intKeys(): Int[] {
    Int[] ks = [new Int(3), new Int(7), new Int(128), new Int(300), new Int(-2), new Int(1000), new Int(42)];
    return ks;
}

function stringKeys(): String[] {
    String[] ks = [new String(""), new String("a"), new String("bc"), new String("def"),
                   new String("a key longer than sixteen chars"), new String("xyz"), new String("absent")];
    return ks;
}

function cellKeys(): CellKey[] {
    CellKey[] ks = [new CellKey(0, 0), new CellKey(0, 1), new CellKey(1, 0), new CellKey(1, 1),
                    new CellKey(2, 0), new CellKey(2, 1), new CellKey(9, 9)];
    return ks;
}

function pinKeys(): PinKey[] {
    PinKey[] ks = [new PinKey(0, 0), new PinKey(0, 1), new PinKey(1, 0), new PinKey(1, 1),
                   new PinKey(2, 0), new PinKey(2, 1), new PinKey(9, 9)];
    return ks;
}

function <K> nullKeys(K[] ks): void {
    HashMap<K, Int> hm = new HashMap<K, Int>();
    hm.put(ks[0], new Int(1));
    hm.put(ks[1], new Int(2));
    Map<K, Int> m = hm;

    try {
        m.put(null, new Int(3));
        print("put: no throw");
    } catch (IllegalArgumentException e) {
        print("put: " + e.getMessage());
    }
    try {
        m.get(null);
        print("get: no throw");
    } catch (IllegalArgumentException e) {
        print("get: " + e.getMessage());
    }
    try {
        m.containsKey(null);
        print("containsKey: no throw");
    } catch (IllegalArgumentException e) {
        print("containsKey: " + e.getMessage());
    }
    try {
        m.remove(null);
        print("remove: no throw");
    } catch (IllegalArgumentException e) {
        print("remove: " + e.getMessage());
    }
    print("size unchanged: " + m.size());
    print("get present: " + m.get(ks[1]));
    print("containsKey present: " + m.containsKey(ks[0]));
}

function main(): void {
    print("== Grid ==");
    nullKeys<GridKey>(gridKeys());
    print("== Int ==");
    nullKeys<Int>(intKeys());
    print("== String ==");
    nullKeys<String>(stringKeys());
    print("== Cell ==");
    nullKeys<CellKey>(cellKeys());
    print("== Pin ==");
    nullKeys<PinKey>(pinKeys());
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// put: HashMap.put: key cannot be null
// get: HashMap.get: key cannot be null
// containsKey: HashMap.containsKey: key cannot be null
// remove: HashMap.remove: key cannot be null
// size unchanged: 2
// get present: 2
// containsKey present: true
