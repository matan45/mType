// MYT-570: HashSet set algebra gives the same answers for every element kind.
// One generic scenario runs against five collections with the same logical
// content (ids 0..5 stored, id 6 never stored). GridKey and PinKey run the
// .mt bodies; Int, String and CellKey get the native store. GridKey runs
// first so a script-path collection warms the shared call sites.
// a = ids {0,1,2,3}, b = ids {2,3,4,5}. Covered: union, intersection,
// difference, isSubsetOf, isSupersetOf (true, false, empty set), the same
// through a Set<K> receiver, and add/contains on a result.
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

// The id of a key is its index in ks, found with equals (never ==).
function <K> idOf(K[] ks, K k): int {
    for (int i = 0; i < ks.length; i++) {
        if (ks[i].equals(k)) {
            return i;
        }
    }
    return -1;
}

function <K> setOf(K[] ks, int first, int last): HashSet<K> {
    HashSet<K> s = new HashSet<K>();
    for (int i = first; i <= last; i++) {
        s.add(ks[i]);
    }
    return s;
}

function <K> describe(string label, K[] ks, Set<K> s): void {
    int idSum = 0;
    int unknown = 0;
    K[] items = s.toArray();
    for (K e : items) {
        int id = idOf<K>(ks, e);
        if (id < 0) {
            unknown = unknown + 1;
        } else {
            idSum = idSum + id;
        }
    }
    print(label + ": size " + s.size() + ", idSum " + idSum + ", unknown " + unknown);
}

function <K> algebra(K[] ks): void {
    HashSet<K> a = setOf<K>(ks, 0, 3);
    HashSet<K> b = setOf<K>(ks, 2, 5);
    HashSet<K> none = new HashSet<K>();
    describe<K>("a union b", ks, a.union(b));
    describe<K>("a intersection b", ks, a.intersection(b));
    describe<K>("a difference b", ks, a.difference(b));
    describe<K>("b difference a", ks, b.difference(a));
    describe<K>("a union empty", ks, a.union(none));
    describe<K>("a intersection empty", ks, a.intersection(none));
    print("a isSubsetOf b: " + a.isSubsetOf(b));
    print("(a intersection b) isSubsetOf a: " + a.intersection(b).isSubsetOf(a));
    print("a isSupersetOf (a intersection b): " + a.isSupersetOf(a.intersection(b)));
    print("a isSupersetOf b: " + a.isSupersetOf(b));
    print("empty isSubsetOf a: " + none.isSubsetOf(a));
    print("a isSubsetOf empty: " + a.isSubsetOf(none));
    print("a isSubsetOf a: " + a.isSubsetOf(a));

    Set<K> viaInterface = a;
    Set<K> u = viaInterface.union(b);
    describe<K>("through Set<K>: a union b", ks, u);
    print("result add new: " + u.add(ks[6]));
    print("result add existing: " + u.add(ks[0]));
    print("result contains new: " + u.contains(ks[6]));
    describe<K>("result after add", ks, u);
    describe<K>("a afterwards", ks, a);
    describe<K>("b afterwards", ks, b);
}

function main(): void {
    print("== Grid ==");
    algebra<GridKey>(gridKeys());
    print("== Int ==");
    algebra<Int>(intKeys());
    print("== String ==");
    algebra<String>(stringKeys());
    print("== Cell ==");
    algebra<CellKey>(cellKeys());
    print("== Pin ==");
    algebra<PinKey>(pinKeys());
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// a union b: size 6, idSum 15, unknown 0
// a intersection b: size 2, idSum 5, unknown 0
// a difference b: size 2, idSum 1, unknown 0
// b difference a: size 2, idSum 9, unknown 0
// a union empty: size 4, idSum 6, unknown 0
// a intersection empty: size 0, idSum 0, unknown 0
// a isSubsetOf b: false
// (a intersection b) isSubsetOf a: true
// a isSupersetOf (a intersection b): true
// a isSupersetOf b: false
// empty isSubsetOf a: true
// a isSubsetOf empty: false
// a isSubsetOf a: true
// through Set<K>: a union b: size 6, idSum 15, unknown 0
// result add new: true
// result add existing: false
// result contains new: true
// result after add: size 7, idSum 21, unknown 0
// a afterwards: size 4, idSum 6, unknown 0
// b afterwards: size 4, idSum 14, unknown 0
