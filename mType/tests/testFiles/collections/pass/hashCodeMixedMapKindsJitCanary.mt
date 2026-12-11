// MYT-617 regression test (JIT only), hashCode variant: added by MYT-614
// (item 5) as a CANARY, fixed by MYT-570. HashMap.hashCode() reads its entries
// through this.getKeys() / this.getValues(), which the native store answers
// for a store-backed map (Int keys here). The JIT's inlined and
// direct-dispatch call paths guard by class only, and a script-path map
// (GridKey keys, hand-written equals/hashCode) has the same class. So when
// hashCode() was compiled with its self-call sites warmed by the script-path
// map, those calls ran the .mt bodies on the store-backed map, read its empty
// script arrays, and hashCode() returned 0 (301 of the 400 store-backed calls
// below). The three steps in main() are what it took: the script bodies of
// getKeys()/getValues() compiled first, then hashCode()'s call sites warmed by
// the script-path map alone, then both kinds past hashCode()'s own compile
// threshold. MYT-570 sends such call sites to the generic call, which checks
// the native store (vm/jit/NativeStoreCallGate.hpp).
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";

class GridKey {
    int row;
    int col;

    constructor(int row, int col) {
        this.row = row;
        this.col = col;
    }

    public function hashCode(): int {
        return this.row * 32 + this.col;
    }

    public function equals(GridKey other): bool {
        return this.row == other.row && this.col == other.col;
    }
}

function entryCount(HashMap<GridKey, Int> m): int {
    GridKey[] ks = m.getKeys();
    Int[] vs = m.getValues();
    return ks.length + vs.length;
}

function hashOfIntMap(HashMap<Int, Int> m): int {
    return m.hashCode();
}

function hashOfGridMap(HashMap<GridKey, Int> m): int {
    return m.hashCode();
}

function main(): void {
    HashMap<Int, Int> intMap = new HashMap<Int, Int>();
    HashMap<GridKey, Int> gridMap = new HashMap<GridKey, Int>();
    for (int i = 0; i < 4; i = i + 1) {
        intMap.put(new Int(i), new Int(2 * i + 1));
        gridMap.put(new GridKey(i, i + 1), new Int(3 * i + 2));
    }

    // 1. Compile the script bodies of getKeys() and getValues().
    int entries = 0;
    for (int j = 0; j < 300; j = j + 1) {
        entries = entries + entryCount(gridMap);
    }
    int intHash = hashOfIntMap(intMap);
    int gridHash = hashOfGridMap(gridMap);

    // 2. Warm hashCode()'s self-call sites with the script-path map only.
    int badGridCalls = 0;
    for (int j = 0; j < 80; j = j + 1) {
        if (hashOfGridMap(gridMap) != gridHash) {
            badGridCalls = badGridCalls + 1;
        }
    }

    // 3. Both kinds, past the compile threshold of hashCode().
    int badIntCalls = 0;
    for (int j = 0; j < 400; j = j + 1) {
        if (hashOfGridMap(gridMap) != gridHash) {
            badGridCalls = badGridCalls + 1;
        }
        if (hashOfIntMap(intMap) != intHash) {
            badIntCalls = badIntCalls + 1;
        }
    }
    print("entries counted: " + entries);
    print("store-backed map hash is not zero: " + (intHash != 0));
    print("bad store-backed calls: " + badIntCalls);
    print("bad script-path calls: " + badGridCalls);
}
main();

// Expected output:
// entries counted: 2400
// store-backed map hash is not zero: true
// bad store-backed calls: 0
// bad script-path calls: 0
