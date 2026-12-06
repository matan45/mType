// MYT-570: HashSet core methods give the same answers for every element kind.
// One generic scenario runs against five collections with the same logical
// content (ids 0..5 stored, id 6 never stored). GridKey and PinKey run the
// .mt bodies; Int, String and CellKey get the native store. GridKey runs
// first so a script-path collection warms the shared call sites.
// Covered: both constructors (capacity 4 forces a resize), add (new and
// duplicate), contains, remove, size, empty, toArray, iterator, for-each,
// stream().count(), addAll (with duplicates), clear.
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/Iterator.mt";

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
function <K> idOf(K[] ks, K k): int {
    for (int i = 0; i < ks.length; i++) {
        if (ks[i].equals(k)) {
            return i;
        }
    }
    return -1;
}

function <K> keyReport(string label, K[] ks, K[] seen): void {
    int idSum = 0;
    int unknown = 0;
    for (K k : seen) {
        int id = idOf<K>(ks, k);
        if (id < 0) {
            unknown = unknown + 1;
        } else {
            idSum = idSum + id;
        }
    }
    print(label + ": count " + seen.length + ", idSum " + idSum + ", unknown " + unknown);
}

function <K> setCore(K[] ks): void {
    HashSet<K> s = new HashSet<K>();
    print("empty at start: " + s.isEmpty());
    int added = 0;
    for (int i = 0; i < 6; i++) {
        if (s.add(ks[i])) {
            added = added + 1;
        }
    }
    print("new adds returning true: " + added);
    print("duplicate add: " + s.add(ks[3]));
    print("size: " + s.size());
    print("empty: " + s.isEmpty());
    print("contains present: " + s.contains(ks[4]));
    print("contains absent: " + s.contains(ks[6]));
    keyReport<K>("toArray", ks, s.toArray());

    int iterCount = 0;
    int iterIds = 0;
    Iterator<K> it = s.iterator();
    while (it.hasNext()) {
        iterIds = iterIds + idOf<K>(ks, it.next());
        iterCount = iterCount + 1;
    }
    print("iterator: count " + iterCount + ", idSum " + iterIds);

    int forCount = 0;
    int forIds = 0;
    for (K e : s) {
        forIds = forIds + idOf<K>(ks, e);
        forCount = forCount + 1;
    }
    print("for-each: count " + forCount + ", idSum " + forIds);
    print("stream count: " + s.stream().count());

    print("remove present: " + s.remove(ks[1]));
    print("remove again: " + s.remove(ks[1]));
    print("remove absent: " + s.remove(ks[6]));
    print("contains removed: " + s.contains(ks[1]));
    keyReport<K>("after remove", ks, s.toArray());

    s.clear();
    print("size after clear: " + s.size());
    print("empty after clear: " + s.isEmpty());
    print("contains after clear: " + s.contains(ks[0]));

    HashSet<K> small = new HashSet<K>(4);
    small.addAll(ks);
    small.addAll(ks);
    keyReport<K>("capacity constructor, addAll twice", ks, small.toArray());
}

function main(): void {
    print("== Grid ==");
    setCore<GridKey>(gridKeys());
    print("== Int ==");
    setCore<Int>(intKeys());
    print("== String ==");
    setCore<String>(stringKeys());
    print("== Cell ==");
    setCore<CellKey>(cellKeys());
    print("== Pin ==");
    setCore<PinKey>(pinKeys());
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// empty at start: true
// new adds returning true: 6
// duplicate add: false
// size: 6
// empty: false
// contains present: true
// contains absent: false
// toArray: count 6, idSum 15, unknown 0
// iterator: count 6, idSum 15
// for-each: count 6, idSum 15
// stream count: 6
// remove present: true
// remove again: false
// remove absent: false
// contains removed: false
// after remove: count 5, idSum 14, unknown 0
// size after clear: 0
// empty after clear: true
// contains after clear: false
// capacity constructor, addAll twice: count 7, idSum 21, unknown 0
