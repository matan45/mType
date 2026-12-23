// MYT-570: bootstrap for the native-store callback tests in CollectionsTestSuite
// ("MYT-570 Native Store Attached To Collections Created By Compiled Code",
// "MYT-570 ScriptAPI callMethod On A Store-Backed Map").
// Declarations only: a callback bootstrap's top-level code does not run.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

// Hand-written equals/hashCode: a map keyed by this class runs HashMap.mt.
class GridKey {
    int row;
    int col;
    constructor(int row, int col) { this.row = row; this.col = col; }
    public function hashCode(): int { return this.row * 31 + this.col; }
    public function equals(GridKey other): bool { return this.row == other.row && this.col == other.col; }
}

// MYT-621 (item 7): no equals/hashCode of its own and int fields only, so the
// compiler synthesizes both and a map keyed by it uses the native shape store.
// A callback bootstrap used to be compiled without the optimizer passes, so
// this class had neither there.
class CellKey {
    int row;
    int col;
    constructor(int row, int col) { this.row = row; this.col = col; }
}

function cellKeyMapLoop(): HashMap<CellKey, Int> {
    HashMap<CellKey, Int> last = new HashMap<CellKey, Int>();
    for (int i = 0; i < 600; i++) {
        last = new HashMap<CellKey, Int>();
        last.put(new CellKey(i, i), new Int(i));
        last.put(new CellKey(i, i), new Int(i + 1));
        last.put(new CellKey(i, i + 1), new Int(i));
    }
    return last;
}

class MarkedCellKey extends CellKey {
    constructor(int row, int col) : super(row, col) {}
}

// The last map holds a key of a subclass, which the native store cannot hold.
function foreignCellKeyMapLoop(): HashMap<CellKey, Int> {
    HashMap<CellKey, Int> last = new HashMap<CellKey, Int>();
    for (int i = 0; i < 600; i++) {
        last = new HashMap<CellKey, Int>(4);
        last.put(new CellKey(i, i), new Int(i));
        if (i == 599) {
            last.put(new MarkedCellKey(i, i), new Int(i + 1));
        }
        last.put(new CellKey(i, i + 1), new Int(i));
    }
    return last;
}

// Each *Loop function creates its collection 600 times in one loop and
// returns the last one. Under the JIT the loop is OSR-compiled after 500
// iterations, so the returned collection was created by compiled code.
function intIntMapLoop(): HashMap<Int, Int> {
    HashMap<Int, Int> last = new HashMap<Int, Int>();
    for (int i = 0; i < 600; i++) {
        last = new HashMap<Int, Int>();
        last.put(new Int(i), new Int(i));
    }
    return last;
}

function stringSetLoop(): HashSet<String> {
    HashSet<String> last = new HashSet<String>();
    for (int i = 0; i < 600; i++) {
        last = new HashSet<String>(8);
        last.add(new String("x"));
    }
    return last;
}

function gridKeyMapLoop(): HashMap<GridKey, Int> {
    HashMap<GridKey, Int> last = new HashMap<GridKey, Int>();
    for (int i = 0; i < 600; i++) {
        last = new HashMap<GridKey, Int>();
        last.put(new GridKey(i, i), new Int(i));
    }
    return last;
}

// T is bound by the caller; freshSet is compiled after 100 of its 600 calls.
function <T> freshSet(): HashSet<T> {
    return new HashSet<T>();
}

function genericSetLoop(): HashSet<Int> {
    HashSet<Int> last = new HashSet<Int>();
    for (int i = 0; i < 600; i++) {
        last = freshSet<Int>();
    }
    return last;
}

// HashSet.union creates its result with `new HashSet<T>()`; union is
// compiled after 100 of its 600 calls.
function unionLoop(): Set<Int> {
    HashSet<Int> a = new HashSet<Int>();
    a.add(new Int(1));
    a.add(new Int(2));
    HashSet<Int> b = new HashSet<Int>();
    b.add(new Int(2));
    b.add(new Int(3));
    Set<Int> last = a.union(b);
    for (int i = 0; i < 600; i++) {
        last = a.union(b);
    }
    return last;
}

function makeIntIntMapOfThree(): HashMap<Int, Int> {
    HashMap<Int, Int> m = new HashMap<Int, Int>();
    m.put(new Int(1), new Int(10));
    m.put(new Int(2), new Int(20));
    m.put(new Int(3), new Int(30));
    return m;
}
