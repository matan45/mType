// MYT-571: a null element throws IllegalArgumentException for every element
// kind. Before MYT-571 the HashSet.mt bodies (GridKey, PinKey) printed an
// error and returned false, while the native store (Int, String, CellKey)
// returned false silently. Now the store declines a null element and the
// HashSet.mt body throws, so all five "== X ==" blocks print the same lines.
// Null reaches the set through a Set<T> receiver (a class receiver rejects
// null at compile time, MT-E2007). The set is unchanged after each rejection.
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/interfaces/Set.mt";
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

// The id of a key is its index in ks, found with equals (never ==).
function <K> nullElements(K[] ks): void {
    HashSet<K> hs = new HashSet<K>();
    hs.add(ks[0]);
    hs.add(ks[1]);
    Set<K> s = hs;

    try {
        s.add(null);
        print("add: no throw");
    } catch (IllegalArgumentException e) {
        print("add: " + e.getMessage());
    }
    try {
        s.contains(null);
        print("contains: no throw");
    } catch (IllegalArgumentException e) {
        print("contains: " + e.getMessage());
    }
    try {
        s.remove(null);
        print("remove: no throw");
    } catch (IllegalArgumentException e) {
        print("remove: " + e.getMessage());
    }
    print("size unchanged: " + s.size());
    print("contains present: " + s.contains(ks[1]));
}

function main(): void {
    print("== Grid ==");
    nullElements<GridKey>(gridKeys());
    print("== Int ==");
    nullElements<Int>(intKeys());
    print("== String ==");
    nullElements<String>(stringKeys());
    print("== Cell ==");
    nullElements<CellKey>(cellKeys());
    print("== Pin ==");
    nullElements<PinKey>(pinKeys());
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// add: HashSet.add: element cannot be null
// contains: HashSet.contains: element cannot be null
// remove: HashSet.remove: element cannot be null
// size unchanged: 2
// contains present: true
