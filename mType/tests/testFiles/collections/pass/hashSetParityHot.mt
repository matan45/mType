// MYT-570: hot HashSet parity (acceptance 6).
// All five key kinds go through the same call sites in one loop of 600
// rounds: the round loop is OSR-compiled and the generic churn function is
// compiled after 100 of its 3000 calls, so the HashMap.mt / HashSet.mt
// methods it calls are compiled with call sites warmed by both script-path
// (GridKey, PinKey) and store-backed (Int, String, CellKey) receivers. That
// mix is what MYT-617 broke under the JIT. Each churn call also creates a
// collection inside compiled code, which must get the native store too
// (MYT-570 bug 4). A round is bad when its checksum differs from the value
// computed by hand below.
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

// `other` holds ids 4, 5, 6. Running sum after each step:
//   6 adds, size 6 -> 6; duplicate add refused -> 106; contains id 4 -> 109;
//   id 6 absent -> 114; remove id 0 -> 121 (ids 1..5 left);
//   toArray id sum 15 -> 136; for-each 2 * 15 -> 166;
//   union {1..6} size 6 * 10 -> 226; intersection {4,5} size 2 * 100 -> 426;
//   difference {1,2,3} size 3 * 1000 -> 3426; intersection subset -> 3443;
//   not a subset of other -> 3462; fresh set via addAll, equal hashCodes -> 3485.
function <K> churnSet(HashSet<K> s, HashSet<K> other, K[] ks): int {
    s.clear();
    for (int i = 0; i < 6; i++) {
        s.add(ks[i]);
    }
    int sum = s.size();
    if (!s.add(ks[2])) {
        sum = sum + 100;
    }
    if (s.contains(ks[4])) {
        sum = sum + 3;
    }
    if (!s.contains(ks[6])) {
        sum = sum + 5;
    }
    if (s.remove(ks[0])) {
        sum = sum + 7;
    }
    K[] items = s.toArray();
    for (K e : items) {
        sum = sum + idOf<K>(ks, e);
    }
    for (K e : s) {
        sum = sum + 2 * idOf<K>(ks, e);
    }
    Set<K> united = s.union(other);
    sum = sum + 10 * united.size();
    Set<K> common = s.intersection(other);
    sum = sum + 100 * common.size();
    Set<K> rest = s.difference(other);
    sum = sum + 1000 * rest.size();
    if (common.isSubsetOf(s)) {
        sum = sum + 17;
    }
    if (!s.isSubsetOf(other)) {
        sum = sum + 19;
    }
    HashSet<K> fresh = new HashSet<K>();
    fresh.addAll(items);
    if (fresh.hashCode() == s.hashCode()) {
        sum = sum + 23;
    }
    return sum;
}

function main(): void {
    GridKey[] gKeys = gridKeys();
    HashSet<GridKey> gMain = new HashSet<GridKey>();
    HashSet<GridKey> gOther = new HashSet<GridKey>();
    gOther.add(gKeys[4]);
    gOther.add(gKeys[5]);
    gOther.add(gKeys[6]);
    int gBad = 0;
    int gLast = 0;
    Int[] nKeys = intKeys();
    HashSet<Int> nMain = new HashSet<Int>();
    HashSet<Int> nOther = new HashSet<Int>();
    nOther.add(nKeys[4]);
    nOther.add(nKeys[5]);
    nOther.add(nKeys[6]);
    int nBad = 0;
    int nLast = 0;
    String[] sKeys = stringKeys();
    HashSet<String> sMain = new HashSet<String>();
    HashSet<String> sOther = new HashSet<String>();
    sOther.add(sKeys[4]);
    sOther.add(sKeys[5]);
    sOther.add(sKeys[6]);
    int sBad = 0;
    int sLast = 0;
    CellKey[] cKeys = cellKeys();
    HashSet<CellKey> cMain = new HashSet<CellKey>();
    HashSet<CellKey> cOther = new HashSet<CellKey>();
    cOther.add(cKeys[4]);
    cOther.add(cKeys[5]);
    cOther.add(cKeys[6]);
    int cBad = 0;
    int cLast = 0;
    PinKey[] pKeys = pinKeys();
    HashSet<PinKey> pMain = new HashSet<PinKey>();
    HashSet<PinKey> pOther = new HashSet<PinKey>();
    pOther.add(pKeys[4]);
    pOther.add(pKeys[5]);
    pOther.add(pKeys[6]);
    int pBad = 0;
    int pLast = 0;
    for (int round = 0; round < 600; round++) {
        gLast = churnSet<GridKey>(gMain, gOther, gKeys);
        if (gLast != 3485) {
            gBad = gBad + 1;
        }
        nLast = churnSet<Int>(nMain, nOther, nKeys);
        if (nLast != 3485) {
            nBad = nBad + 1;
        }
        sLast = churnSet<String>(sMain, sOther, sKeys);
        if (sLast != 3485) {
            sBad = sBad + 1;
        }
        cLast = churnSet<CellKey>(cMain, cOther, cKeys);
        if (cLast != 3485) {
            cBad = cBad + 1;
        }
        pLast = churnSet<PinKey>(pMain, pOther, pKeys);
        if (pLast != 3485) {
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
// checksum: 3485
// bad rounds: 0
