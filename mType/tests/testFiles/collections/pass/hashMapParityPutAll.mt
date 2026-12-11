// MYT-570: HashMap.putAll() gives the same result for every key kind.
// One generic scenario runs against five collections with the same logical
// content (ids 0..5 stored, id 6 never stored). GridKey and PinKey run the
// .mt bodies; Int, String and CellKey get the native store. GridKey runs
// first so a script-path collection warms the shared call sites.
// Covered: into an empty map, overlapping keys (overwritten), disjoint keys,
// an empty source, the map itself, a capacity-built source, a Map-typed source.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/interfaces/Map.mt";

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

function <K> summary(string label, K[] ks, HashMap<K, Int> m): void {
    int valueSum = 0;
    int pairing = 0;
    K[] keys = m.getKeys();
    for (K k : keys) {
        int v = m.get(k).getValue();
        valueSum = valueSum + v;
        pairing = pairing + idOf<K>(ks, k) * v;
    }
    print(label + ": size " + m.size() + ", values " + valueSum + ", pairing " + pairing);
}

// Values are 10 * id + 1; pairing is the sum of id * value.
// source = ids 0..3: values 64, pairing 146.
function <K> putAllCases(K[] ks): void {
    HashMap<K, Int> source = new HashMap<K, Int>(4);
    for (int i = 0; i < 4; i++) {
        source.put(ks[i], new Int(10 * i + 1));
    }

    HashMap<K, Int> intoEmpty = new HashMap<K, Int>();
    intoEmpty.putAll(source);
    summary<K>("into empty", ks, intoEmpty);

    HashMap<K, Int> overlap = new HashMap<K, Int>();
    overlap.put(ks[2], new Int(500));
    overlap.put(ks[5], new Int(51));
    overlap.putAll(source);
    summary<K>("overlap", ks, overlap);

    HashMap<K, Int> disjoint = new HashMap<K, Int>();
    disjoint.put(ks[4], new Int(41));
    disjoint.put(ks[5], new Int(51));
    disjoint.putAll(source);
    summary<K>("disjoint", ks, disjoint);

    HashMap<K, Int> unchanged = new HashMap<K, Int>();
    unchanged.put(ks[1], new Int(11));
    unchanged.putAll(new HashMap<K, Int>());
    summary<K>("empty source", ks, unchanged);

    HashMap<K, Int> self = new HashMap<K, Int>();
    for (int i = 0; i < 3; i++) {
        self.put(ks[i], new Int(10 * i + 1));
    }
    self.putAll(self);
    summary<K>("itself", ks, self);

    Map<K, Int> typed = source;
    HashMap<K, Int> viaInterface = new HashMap<K, Int>();
    viaInterface.putAll(typed);
    summary<K>("Map-typed source", ks, viaInterface);
    summary<K>("source afterwards", ks, source);
}

function main(): void {
    print("== Grid ==");
    putAllCases<GridKey>(gridKeys());
    print("== Int ==");
    putAllCases<Int>(intKeys());
    print("== String ==");
    putAllCases<String>(stringKeys());
    print("== Cell ==");
    putAllCases<CellKey>(cellKeys());
    print("== Pin ==");
    putAllCases<PinKey>(pinKeys());
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// into empty: size 4, values 64, pairing 146
// overlap: size 5, values 115, pairing 401
// disjoint: size 6, values 156, pairing 565
// empty source: size 1, values 11, pairing 11
// itself: size 3, values 33, pairing 53
// Map-typed source: size 4, values 64, pairing 146
// source afterwards: size 4, values 64, pairing 146
