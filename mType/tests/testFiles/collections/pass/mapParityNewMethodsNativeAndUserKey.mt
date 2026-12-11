// MYT-575: the new Map methods give the same answers for every key kind. GridKey
// and PinKey maps run the HashMap.mt bodies; Int, String and CellKey maps get the
// native store, so AbstractMap's bodies must reach them only through
// get/put/containsKey/remove/getKeys/getValues/size. All five "== X ==" blocks
// print the same lines (registered in kParityFixtures).
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/MapEntry.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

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

// Counts mapping calls through a field: a lambda's write to a captured local
// is lost when another lambda is created later in the same function
// (MYT-622).
class Counter {
    public int n;
    constructor() { this.n = 0; }
}

function <K> idOf(K[] ks, K k): int {
    for (int i = 0; i < ks.length; i++) {
        if (ks[i].equals(k)) {
            return i;
        }
    }
    return -1;
}

function <K> newMethods(K[] ks): void {
    HashMap<K, Int> hm = new HashMap<K, Int>();
    Map<K, Int> m = hm;
    print("isEmpty at start: " + m.isEmpty());
    for (int i = 0; i < 4; i++) {
        m.put(ks[i], new Int(i + 1));
    }
    print("getOrDefault present/absent: " + m.getOrDefault(ks[2], new Int(-1)).getValue() + " " + m.getOrDefault(ks[6], new Int(-1)).getValue());
    Int? was = m.putIfAbsent(ks[0], new Int(100));
    Int? none = m.putIfAbsent(ks[4], new Int(5));
    print("putIfAbsent: " + (was != null) + " " + (none == null) + " size " + m.size());
    Counter calls = new Counter();
    m.computeIfAbsent(ks[5], k -> { calls.n = calls.n + 1; return new Int(6); });
    m.computeIfAbsent(ks[5], k -> { calls.n = calls.n + 1; return new Int(60); });
    print("computeIfAbsent calls " + calls.n + ", value " + m.get(ks[5]).getValue());
    m.computeIfPresent(ks[1], (k, v) -> new Int(v.getValue() * 10));
    m.computeIfPresent(ks[3], (k, v) -> null);
    print("computeIfPresent: " + m.get(ks[1]).getValue() + ", removed " + !m.containsKey(ks[3]));
    m.merge(ks[0], new Int(1), (a, b) -> new Int(a.getValue() + b.getValue()));
    m.merge(ks[6], new Int(7), (a, b) -> new Int(a.getValue() + b.getValue()));
    print("merge: " + m.get(ks[0]).getValue() + " " + m.get(ks[6]).getValue() + " size " + m.size());
    int idSum = 0;
    int valueSum = 0;
    m.forEachEntry((k, v) -> { idSum = idSum + idOf<K>(ks, k); valueSum = valueSum + v.getValue(); });
    print("forEachEntry id sum " + idSum + ", value sum " + valueSum);
    List<K> keys = m.keys();
    List<Int> values = m.values();
    List<MapEntry<K, Int>> entries = m.entries();
    int entryIds = 0;
    for (MapEntry<K, Int> e : entries) {
        entryIds = entryIds + idOf<K>(ks, e.getKey());
    }
    m.clear();
    print("snapshots after clear: " + keys.size() + " " + values.size() + " " + entries.size() + ", entry id sum " + entryIds);
}

function main(): void {
    print("== Grid ==");
    newMethods<GridKey>(gridKeys());
    print("== Int ==");
    newMethods<Int>(intKeys());
    print("== String ==");
    newMethods<String>(stringKeys());
    print("== Cell ==");
    newMethods<CellKey>(cellKeys());
    print("== Pin ==");
    newMethods<PinKey>(pinKeys());
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// isEmpty at start: true
// getOrDefault present/absent: 3 -1
// putIfAbsent: true true size 5
// computeIfAbsent calls 1, value 6
// computeIfPresent: 20, removed true
// merge: 2 7 size 6
// forEachEntry id sum 18, value sum 43
// snapshots after clear: 6 6 6, entry id sum 18
