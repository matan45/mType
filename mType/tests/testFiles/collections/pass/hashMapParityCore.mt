// MYT-570: HashMap core methods give the same answers for every key kind.
// One generic scenario runs against five maps with the same logical content
// (ids 0..5 stored, id 6 never stored). GridKey and PinKey maps run the
// HashMap.mt bodies; Int, String and CellKey maps get the native store.
// GridKey runs first so a script-path map warms the shared call sites.
// Covered: both constructors (capacity 4 forces a resize), put (new key and
// overwrite), get, containsKey, remove, size, empty, containsValue, clear.
import * from "../../lib/collections/HashMap.mt";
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

function <K> core(K[] ks): void {
    HashMap<K, Int> m = new HashMap<K, Int>();
    print("empty at start: " + m.isEmpty());
    print("size at start: " + m.size());

    int newPutsReturningNull = 0;
    for (int i = 0; i < 6; i++) {
        Int old = m.put(ks[i], new Int(10 * i + 1));
        if (old == null) {
            newPutsReturningNull = newPutsReturningNull + 1;
        }
    }
    print("new puts returning null: " + newPutsReturningNull);
    print("size after puts: " + m.size());
    print("empty after puts: " + m.isEmpty());

    Int previous = m.put(ks[2], new Int(99));
    print("overwrite returns previous: " + previous);
    print("size after overwrite: " + m.size());
    print("get overwritten: " + m.get(ks[2]));
    print("get present: " + m.get(ks[4]));
    print("get absent is null: " + (m.get(ks[6]) == null));
    print("containsKey present: " + m.containsKey(ks[5]));
    print("containsKey absent: " + m.containsKey(ks[6]));

    print("remove present: " + m.remove(ks[1]));
    print("remove again: " + m.remove(ks[1]));
    print("remove absent: " + m.remove(ks[6]));
    print("containsKey removed: " + m.containsKey(ks[1]));
    print("size after removes: " + m.size());
    print("containsValue 41: " + m.containsValue(new Int(41)));
    print("containsValue 11 (removed): " + m.containsValue(new Int(11)));

    m.clear();
    print("size after clear: " + m.size());
    print("empty after clear: " + m.isEmpty());
    print("get after clear is null: " + (m.get(ks[0]) == null));
    m.put(ks[3], new Int(31));
    print("reuse after clear: " + m.size() + " " + m.get(ks[3]));

    HashMap<K, Int> small = new HashMap<K, Int>(4);
    for (int i = 0; i < 6; i++) {
        small.put(ks[i], new Int(10 * i + 1));
    }
    int found = 0;
    for (int i = 0; i < 6; i++) {
        if (small.get(ks[i]).getValue() == 10 * i + 1) {
            found = found + 1;
        }
    }
    print("capacity constructor: size " + small.size() + ", found " + found);
}

function main(): void {
    print("== Grid ==");
    core<GridKey>(gridKeys());
    print("== Int ==");
    core<Int>(intKeys());
    print("== String ==");
    core<String>(stringKeys());
    print("== Cell ==");
    core<CellKey>(cellKeys());
    print("== Pin ==");
    core<PinKey>(pinKeys());
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// empty at start: true
// size at start: 0
// new puts returning null: 6
// size after puts: 6
// empty after puts: false
// overwrite returns previous: 21
// size after overwrite: 6
// get overwritten: 99
// get present: 41
// get absent is null: true
// containsKey present: true
// containsKey absent: false
// remove present: true
// remove again: false
// remove absent: false
// containsKey removed: false
// size after removes: 5
// containsValue 41: true
// containsValue 11 (removed): false
// size after clear: 0
// empty after clear: true
// get after clear is null: true
// reuse after clear: 1 31
// capacity constructor: size 6, found 6
