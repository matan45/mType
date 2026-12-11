// MYT-570: HashMap views and iterators give the same entries for every key kind.
// One generic scenario runs against five collections with the same logical
// content (ids 0..5 stored, id 6 never stored). GridKey and PinKey run the
// .mt bodies; Int, String and CellKey get the native store. GridKey runs
// first so a script-path collection warms the shared call sites.
// Covered: getKeys, toArray, getValues (aligned with getKeys), iterator,
// for-each over the map, entryIterator, valueIterator; empty, full, after remove.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/interfaces/MapEntry.mt";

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

function <K> walk(string label, K[] ks, HashMap<K, Int> m): void {
    keyReport<K>(label + " getKeys", ks, m.getKeys());
    keyReport<K>(label + " toArray", ks, m.toArray());

    Int[] values = m.getValues();
    int valueSum = 0;
    for (Int v : values) {
        valueSum = valueSum + v.getValue();
    }
    print(label + " getValues: count " + values.length + ", sum " + valueSum);

    K[] keys = m.getKeys();
    int aligned = 0;
    for (int i = 0; i < keys.length; i++) {
        if (values[i].getValue() == 10 * idOf<K>(ks, keys[i]) + 1) {
            aligned = aligned + 1;
        }
    }
    print(label + " getKeys/getValues aligned: " + aligned);

    int iterCount = 0;
    int iterIds = 0;
    Iterator<K> it = m.iterator();
    while (it.hasNext()) {
        iterIds = iterIds + idOf<K>(ks, it.next());
        iterCount = iterCount + 1;
    }
    print(label + " iterator: count " + iterCount + ", idSum " + iterIds);

    int forCount = 0;
    int forIds = 0;
    for (K k : m) {
        forIds = forIds + idOf<K>(ks, k);
        forCount = forCount + 1;
    }
    print(label + " for-each: count " + forCount + ", idSum " + forIds);

    int entryCount = 0;
    int pairing = 0;
    Iterator<MapEntry<K, Int>> entries = m.entryIterator();
    while (entries.hasNext()) {
        MapEntry<K, Int> e = entries.next();
        pairing = pairing + idOf<K>(ks, e.getKey()) * e.getValue().getValue();
        entryCount = entryCount + 1;
    }
    print(label + " entryIterator: count " + entryCount + ", pairing " + pairing);

    int valueCount = 0;
    int valueIterSum = 0;
    Iterator<Int> valueIt = m.valueIterator();
    while (valueIt.hasNext()) {
        valueIterSum = valueIterSum + valueIt.next().getValue();
        valueCount = valueCount + 1;
    }
    print(label + " valueIterator: count " + valueCount + ", sum " + valueIterSum);
}

// Values are 10 * id + 1. Full: ids 0..5 (idSum 15, values 156, pairing
// sum of id * value = 565). After removing ids 0 and 3: idSum 12, values 124,
// pairing 472.
function <K> iteration(K[] ks): void {
    HashMap<K, Int> m = new HashMap<K, Int>();
    walk<K>("empty", ks, m);
    for (int i = 0; i < 6; i++) {
        m.put(ks[i], new Int(10 * i + 1));
    }
    walk<K>("full", ks, m);
    m.remove(ks[0]);
    m.remove(ks[3]);
    walk<K>("after remove", ks, m);
}

function main(): void {
    print("== Grid ==");
    iteration<GridKey>(gridKeys());
    print("== Int ==");
    iteration<Int>(intKeys());
    print("== String ==");
    iteration<String>(stringKeys());
    print("== Cell ==");
    iteration<CellKey>(cellKeys());
    print("== Pin ==");
    iteration<PinKey>(pinKeys());
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// empty getKeys: count 0, idSum 0, unknown 0
// empty toArray: count 0, idSum 0, unknown 0
// empty getValues: count 0, sum 0
// empty getKeys/getValues aligned: 0
// empty iterator: count 0, idSum 0
// empty for-each: count 0, idSum 0
// empty entryIterator: count 0, pairing 0
// empty valueIterator: count 0, sum 0
// full getKeys: count 6, idSum 15, unknown 0
// full toArray: count 6, idSum 15, unknown 0
// full getValues: count 6, sum 156
// full getKeys/getValues aligned: 6
// full iterator: count 6, idSum 15
// full for-each: count 6, idSum 15
// full entryIterator: count 6, pairing 565
// full valueIterator: count 6, sum 156
// after remove getKeys: count 4, idSum 12, unknown 0
// after remove toArray: count 4, idSum 12, unknown 0
// after remove getValues: count 4, sum 124
// after remove getKeys/getValues aligned: 4
// after remove iterator: count 4, idSum 12
// after remove for-each: count 4, idSum 12
// after remove entryIterator: count 4, pairing 472
// after remove valueIterator: count 4, sum 124
