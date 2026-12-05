// MYT-617 regression test (JIT only; a CANARY until MYT-570 fixed it), found
// by MYT-568 map_iteration_hot: once sumIntEntries tiers up (its 101st call),
// entryIterator() on a native-store HashMap<Int, Int> yielded no entries
// whenever a script-path HashMap<GridKey, Int> (hand-written equals/hashCode)
// was iterated by keys AND by entries in the same loop. The JIT's inlined and
// direct call paths guard by class only, and both maps are HashMaps, so the
// getKeys()/getValues() self-calls ran the .mt bodies on the store-backed
// map's empty fields. MYT-570 sends such call sites to the generic call,
// which checks the native store (vm/jit/NativeStoreCallGate.hpp).

import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/MapEntry.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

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

function main(): void {
    HashMap<Int, Int> intMap = new HashMap<Int, Int>();
    HashMap<GridKey, Int> gridMap = new HashMap<GridKey, Int>();
    for (int r = 0; r < 2; r = r + 1) {
        for (int c = 0; c < 2; c = c + 1) {
            int i = r * 2 + c;
            intMap.put(new Int(i), new Int(2 * i + 1));
            gridMap.put(new GridKey(r, c), new Int(3 * i + 2));
        }
    }

    int badCalls = 0;
    int intEntries = 0;
    int gridKeys = 0;
    int gridEntries = 0;
    for (int j = 0; j < 120; j = j + 1) {
        int ie = sumIntEntries(intMap);
        if (ie != 34) {
            badCalls = badCalls + 1;
        }
        intEntries = intEntries + ie;
        gridKeys = gridKeys + sumGridKeys(gridMap);
        gridEntries = gridEntries + sumGridEntries(gridMap);
    }

    print("int entries: " + intEntries);
    print("bad int-entry passes: " + badCalls);
    print("grid keys: " + gridKeys);
    print("grid entries: " + gridEntries);
}
main();

// Expected output:
// int entries: 4080
// bad int-entry passes: 0
// grid keys: 1920
// grid entries: 74880
