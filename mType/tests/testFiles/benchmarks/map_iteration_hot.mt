// MYT-568: baseline for HashMap iteration over keys and entries before the
// MYT-573 base-class refactor (AbstractMap). TARGET: ~0.3-1s JIT-on.
// Keys: for-each over a class-typed HashMap parameter -> HashMap.iterator()
// (keys, over getKeys()). Entries: explicit entryIterator() + MapEntry
// (no entries() view until MYT-575).
// Two key shapes, one per storage backend:
//   - HashMap<Int, Int>: primitive key, runs on the native store.
//   - HashMap<GridKey, Int>: hand-written hashCode/equals, runs the script
//     HashMap.mt path (same shape as collections/pass/ifaceMapHashMapUserKey.mt).
// GridKey.hashCode = row * 32 + col gives every key a distinct hash.
// Checksums are sums of products, so iteration order (and native vs script
// slot order) cannot change them; key * value also catches key/value
// mispairing in the entries pass.
// The two maps run in separate loops on purpose: interleaving them in one
// loop makes the JIT-compiled Int-entries pass return 0 after tier-up
// (MYT-617; canary collections/pass/hashMapNativeStoreEntryIteratorJitCanary.mt).
// Once MYT-617 is fixed this can go back to one interleaved loop.

import * from "../lib/collections/HashMap.mt";
import * from "../lib/interfaces/MapEntry.mt";
import * from "../lib/Iterator.mt";
import * from "../lib/primitives/Int.mt";

class GridKey {
    int row;
    int col;

    constructor(int row, int col) {
        this.row = row;
        this.col = col;
    }

    public function getRow(): int {
        return this.row;
    }

    public function getCol(): int {
        return this.col;
    }

    public function hashCode(): int {
        return this.row * 32 + this.col;
    }

    public function equals(GridKey other): bool {
        return this.row == other.row && this.col == other.col;
    }
}

function sumIntKeys(HashMap<Int, Int> m): int {
    int s = 0;
    for (Int k : m) {
        s = s + k.getValue();
    }
    return s;
}

function sumIntEntries(HashMap<Int, Int> m): int {
    int s = 0;
    Iterator<MapEntry<Int, Int>> it = m.entryIterator();
    while (it.hasNext()) {
        MapEntry<Int, Int> e = it.next();
        Int k = e.getKey();
        Int v = e.getValue();
        s = s + k.getValue() * v.getValue();
    }
    it.close();
    return s;
}

function sumGridKeys(HashMap<GridKey, Int> m): int {
    int s = 0;
    for (GridKey k : m) {
        s = s + k.getRow() * 7 + k.getCol();
    }
    return s;
}

function sumGridEntries(HashMap<GridKey, Int> m): int {
    int s = 0;
    Iterator<MapEntry<GridKey, Int>> it = m.entryIterator();
    while (it.hasNext()) {
        MapEntry<GridKey, Int> e = it.next();
        GridKey k = e.getKey();
        Int v = e.getValue();
        s = s + (k.getRow() * 32 + k.getCol()) * v.getValue();
    }
    it.close();
    return s;
}

int SIDE = 32;
HashMap<Int, Int> intMap = new HashMap<Int, Int>();
HashMap<GridKey, Int> gridMap = new HashMap<GridKey, Int>();
for (int r = 0; r < SIDE; r = r + 1) {
    for (int c = 0; c < SIDE; c = c + 1) {
        int i = r * SIDE + c;
        intMap.put(new Int(i), new Int(2 * i + 1));
        gridMap.put(new GridKey(r, c), new Int(3 * i + 2));
    }
}

int N = 40;
int intKeys = 0;
int intEntries = 0;
int gridKeys = 0;
int gridEntries = 0;
for (int j = 0; j < N; j = j + 1) {
    intKeys = intKeys + sumIntKeys(intMap);
    intEntries = intEntries + sumIntEntries(intMap);
}
for (int j = 0; j < N; j = j + 1) {
    gridKeys = gridKeys + sumGridKeys(gridMap);
    gridEntries = gridEntries + sumGridEntries(gridMap);
}

print("map_iteration_hot intKeys=" + intKeys + " intEntries=" + intEntries + " gridKeys=" + gridKeys + " gridEntries=" + gridEntries);
