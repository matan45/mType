// MYT-570: hot HashMap parity (acceptance 6).
// All five key kinds go through the same call sites in one loop of 600
// rounds: the round loop is OSR-compiled and the generic churn function is
// compiled after 100 of its 3000 calls, so the HashMap.mt / HashSet.mt
// methods it calls are compiled with call sites warmed by both script-path
// (GridKey, PinKey) and store-backed (Int, String, CellKey) receivers. That
// mix is what MYT-617 broke under the JIT. Each churn call also creates a
// collection inside compiled code, which must get the native store too
// (MYT-570 bug 4). A round is bad when its checksum differs from the value
// computed by hand below.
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

// Values are 10 * id + 1. Running sum after each step:
//   6 puts, size 6 -> 6; get id 3 (31) -> 37; id 6 absent -> 137;
//   remove id 0 -> 144 (ids 1..5 left); containsValue 41 -> 147;
//   getKeys length 5 -> 152; getValues sum 155 -> 307;
//   entryIterator pairing (sum of id * value) 565 -> 872;
//   for-each id sum 15 -> 887; fresh map via putAll, size 5 -> 892;
//   equal hashCodes -> 903; non-zero hashCode -> 916.
function <K> churn(HashMap<K, Int> m, K[] ks): int {
    m.clear();
    for (int i = 0; i < 6; i++) {
        m.put(ks[i], new Int(10 * i + 1));
    }
    int sum = m.size();
    sum = sum + m.get(ks[3]).getValue();
    if (!m.containsKey(ks[6])) {
        sum = sum + 100;
    }
    if (m.remove(ks[0])) {
        sum = sum + 7;
    }
    if (m.containsValue(new Int(41))) {
        sum = sum + 3;
    }
    K[] keys = m.getKeys();
    sum = sum + keys.length;
    Int[] values = m.getValues();
    for (Int v : values) {
        sum = sum + v.getValue();
    }
    Iterator<MapEntry<K, Int>> entries = m.entryIterator();
    while (entries.hasNext()) {
        MapEntry<K, Int> e = entries.next();
        sum = sum + idOf<K>(ks, e.getKey()) * e.getValue().getValue();
    }
    for (K k : m) {
        sum = sum + idOf<K>(ks, k);
    }
    HashMap<K, Int> fresh = new HashMap<K, Int>();
    fresh.putAll(m);
    sum = sum + fresh.size();
    if (fresh.hashCode() == m.hashCode()) {
        sum = sum + 11;
    }
    if (fresh.hashCode() != 0) {
        sum = sum + 13;
    }
    return sum;
}

function main(): void {
    GridKey[] gKeys = gridKeys();
    HashMap<GridKey, Int> gMain = new HashMap<GridKey, Int>();
    int gBad = 0;
    int gLast = 0;
    Int[] nKeys = intKeys();
    HashMap<Int, Int> nMain = new HashMap<Int, Int>();
    int nBad = 0;
    int nLast = 0;
    String[] sKeys = stringKeys();
    HashMap<String, Int> sMain = new HashMap<String, Int>();
    int sBad = 0;
    int sLast = 0;
    CellKey[] cKeys = cellKeys();
    HashMap<CellKey, Int> cMain = new HashMap<CellKey, Int>();
    int cBad = 0;
    int cLast = 0;
    PinKey[] pKeys = pinKeys();
    HashMap<PinKey, Int> pMain = new HashMap<PinKey, Int>();
    int pBad = 0;
    int pLast = 0;
    for (int round = 0; round < 600; round++) {
        gLast = churn<GridKey>(gMain, gKeys);
        if (gLast != 916) {
            gBad = gBad + 1;
        }
        nLast = churn<Int>(nMain, nKeys);
        if (nLast != 916) {
            nBad = nBad + 1;
        }
        sLast = churn<String>(sMain, sKeys);
        if (sLast != 916) {
            sBad = sBad + 1;
        }
        cLast = churn<CellKey>(cMain, cKeys);
        if (cLast != 916) {
            cBad = cBad + 1;
        }
        pLast = churn<PinKey>(pMain, pKeys);
        if (pLast != 916) {
            pBad = pBad + 1;
        }
    }
    print("== Grid ==");
    print("checksum: " + gLast);
    print("bad rounds: " + gBad);
    print("== Int ==");
    print("checksum: " + nLast);
    print("bad rounds: " + nBad);
    print("== String ==");
    print("checksum: " + sLast);
    print("bad rounds: " + sBad);
    print("== Cell ==");
    print("checksum: " + cLast);
    print("bad rounds: " + cBad);
    print("== Pin ==");
    print("checksum: " + pLast);
    print("bad rounds: " + pBad);
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// checksum: 916
// bad rounds: 0
