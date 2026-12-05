// MYT-570: HashSet.hashCode() follows the content for every element kind.
// One generic scenario runs against five collections with the same logical
// content (ids 0..5 stored, id 6 never stored). GridKey and PinKey run the
// .mt bodies; Int, String and CellKey get the native store. GridKey runs
// first so a script-path collection warms the shared call sites.
// Rules: equal for equal content (other insertion order, capacity, or a
// union of two halves), different for different content, 0 when empty,
// non-zero when not. Only comparisons are printed.
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/interfaces/Set.mt";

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

function <K> setOf(K[] ks, int first, int last): HashSet<K> {
    HashSet<K> s = new HashSet<K>();
    for (int i = first; i <= last; i++) {
        s.add(ks[i]);
    }
    return s;
}

function <K> filledSet(K[] ks, int capacity, bool reverse): HashSet<K> {
    HashSet<K> s = new HashSet<K>(capacity);
    for (int j = 0; j < 6; j++) {
        int i = j;
        if (reverse) {
            i = 5 - j;
        }
        s.add(ks[i]);
    }
    return s;
}

function <K> hashCodes(K[] ks): void {
    HashSet<K> empty = new HashSet<K>();
    print("empty set hashCode is 0: " + (empty.hashCode() == 0));
    HashSet<K> a = filledSet<K>(ks, 32, false);
    HashSet<K> b = filledSet<K>(ks, 4, true);
    print("non-empty hashCode is not 0: " + (a.hashCode() != 0));
    print("same content, other order and capacity: " + (a.hashCode() == b.hashCode()));
    print("stable: " + (a.hashCode() == a.hashCode()));
    Set<K> halves = setOf<K>(ks, 0, 2).union(setOf<K>(ks, 3, 5));
    print("union of two halves equal: " + (halves.hashCode() == a.hashCode()));

    HashSet<K> c = filledSet<K>(ks, 32, false);
    c.remove(ks[5]);
    print("removed element differs: " + (c.hashCode() != a.hashCode()));
    c.add(ks[5]);
    print("re-added element equal: " + (c.hashCode() == a.hashCode()));
    c.remove(ks[5]);
    c.add(ks[6]);
    print("other element differs: " + (c.hashCode() != a.hashCode()));
    c.clear();
    print("cleared hashCode is 0: " + (c.hashCode() == 0));
}

function main(): void {
    print("== Grid ==");
    hashCodes<GridKey>(gridKeys());
    print("== Int ==");
    hashCodes<Int>(intKeys());
    print("== String ==");
    hashCodes<String>(stringKeys());
    print("== Cell ==");
    hashCodes<CellKey>(cellKeys());
    print("== Pin ==");
    hashCodes<PinKey>(pinKeys());
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// empty set hashCode is 0: true
// non-empty hashCode is not 0: true
// same content, other order and capacity: true
// stable: true
// union of two halves equal: true
// removed element differs: true
// re-added element equal: true
// other element differs: true
// cleared hashCode is 0: true
