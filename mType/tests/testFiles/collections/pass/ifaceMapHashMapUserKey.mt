// MYT-566: drives HashMap through Map<K, Int>-typed receivers keyed by user
// classes: GridKey (hand-written equals/hashCode, script HashMap.mt path) and
// CellKey (synthesized equals/hashCode, native shape store). Full Map surface
// plus Iterable<K>, int literals autoboxed into Int value parameters.
// Class twin: ifaceMapHashMapUserKeyClassTwin.mt (identical .expected).
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

// Hand-written equals/hashCode: the map runs the script HashMap.mt path.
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

    public function hashCode(): int {
        return this.row * 31 + this.col;
    }

    public function equals(GridKey other): bool {
        return this.row == other.row && this.col == other.col;
    }
}

// Int fields only, equals/hashCode synthesized (MYT-274): the map runs on the
// native shape store.
class CellKey {
    int row;
    int col;

    constructor(int row, int col) {
        this.row = row;
        this.col = col;
    }

    public function getRow(): int {
        return this.row;
    }
}

function countSum(Int[] arr): string {
    int s = 0;
    for (int i = 0; i < arr.length; i = i + 1) {
        s = s + arr[i].getValue();
    }
    return "" + arr.length + "/" + s;
}

function rowSumGrid(GridKey[] keys): int {
    int s = 0;
    for (int i = 0; i < keys.length; i = i + 1) {
        s = s + keys[i].getRow();
    }
    return s;
}

function countGridIter(Iterator<GridKey> it): int {
    int n = 0;
    while (it.hasNext()) {
        it.next();
        n = n + 1;
    }
    it.close();
    return n;
}

function rowSumCell(CellKey[] keys): int {
    int s = 0;
    for (int i = 0; i < keys.length; i = i + 1) {
        s = s + keys[i].getRow();
    }
    return s;
}

function countCellIter(Iterator<CellKey> it): int {
    int n = 0;
    while (it.hasNext()) {
        it.next();
        n = n + 1;
    }
    it.close();
    return n;
}

function main(): void {
    print("== GridKey (hand-written equals/hashCode, script HashMap) ==");
    Map<GridKey, Int> g = new HashMap<GridKey, Int>();
    print("empty at start: " + g.isEmpty());
    Int gp = g.put(new GridKey(1, 2), 12);
    print("put previous is null: " + (gp == null));
    g.put(new GridKey(3, 4), 34);
    g.put(new GridKey(5, 6), 56);
    Int gOld = g.put(new GridKey(3, 4), 43);
    print("put equal key previous: " + gOld.getValue());
    print("size: " + g.size());
    print("get equal key: " + g.get(new GridKey(3, 4)).getValue());
    Int gAbsent = g.get(new GridKey(9, 9));
    print("get absent is null: " + (gAbsent == null));
    print("containsKey equal key: " + g.containsKey(new GridKey(5, 6)));
    print("containsKey absent: " + g.containsKey(new GridKey(6, 5)));
    print("containsValue 12: " + g.containsValue(12));
    print("containsValue 34: " + g.containsValue(34));
    print("remove equal key: " + g.remove(new GridKey(1, 2)));
    print("remove again: " + g.remove(new GridKey(1, 2)));
    print("size after remove: " + g.size());
    print("key row sum: " + rowSumGrid(g.getKeys()));
    print("values count/sum: " + countSum(g.getValues()));
    GridKey[] gKeys = g.toArray();
    print("toArray length: " + gKeys.length);
    print("iterator count: " + countGridIter(g.iterator()));
    Map<GridKey, Int> gMore = new HashMap<GridKey, Int>();
    gMore.put(new GridKey(7, 8), 78);
    gMore.put(new GridKey(3, 4), 1);
    g.putAll(gMore);
    print("size after putAll: " + g.size());
    print("get after putAll overwrite: " + g.get(new GridKey(3, 4)).getValue());
    print("hashCode stable: " + (g.hashCode() == g.hashCode()));
    g.clear();
    print("size after clear: " + g.size());
    print("empty after clear: " + g.isEmpty());

    print("== CellKey (synthesized equals/hashCode, native shape store) ==");
    Map<CellKey, Int> c = new HashMap<CellKey, Int>();
    print("empty at start: " + c.isEmpty());
    Int cp = c.put(new CellKey(1, 2), 12);
    print("put previous is null: " + (cp == null));
    c.put(new CellKey(3, 4), 34);
    c.put(new CellKey(5, 6), 56);
    Int cOld = c.put(new CellKey(3, 4), 43);
    print("put equal key previous: " + cOld.getValue());
    print("size: " + c.size());
    print("get equal key: " + c.get(new CellKey(3, 4)).getValue());
    Int cAbsent = c.get(new CellKey(9, 9));
    print("get absent is null: " + (cAbsent == null));
    print("containsKey equal key: " + c.containsKey(new CellKey(5, 6)));
    print("containsKey absent: " + c.containsKey(new CellKey(6, 5)));
    print("containsValue 12: " + c.containsValue(12));
    print("containsValue 34: " + c.containsValue(34));
    print("remove equal key: " + c.remove(new CellKey(1, 2)));
    print("remove again: " + c.remove(new CellKey(1, 2)));
    print("size after remove: " + c.size());
    print("key row sum: " + rowSumCell(c.getKeys()));
    print("values count/sum: " + countSum(c.getValues()));
    CellKey[] cKeys = c.toArray();
    print("toArray length: " + cKeys.length);
    print("iterator count: " + countCellIter(c.iterator()));
    Map<CellKey, Int> cMore = new HashMap<CellKey, Int>();
    cMore.put(new CellKey(7, 8), 78);
    cMore.put(new CellKey(3, 4), 1);
    c.putAll(cMore);
    print("size after putAll: " + c.size());
    print("get after putAll overwrite: " + c.get(new CellKey(3, 4)).getValue());
    print("hashCode stable: " + (c.hashCode() == c.hashCode()));
    c.clear();
    print("size after clear: " + c.size());
    print("empty after clear: " + c.isEmpty());
}
main();

// Expected output:
// == GridKey (hand-written equals/hashCode, script HashMap) ==
// empty at start: true
// put previous is null: true
// put equal key previous: 34
// size: 3
// get equal key: 43
// get absent is null: true
// containsKey equal key: true
// containsKey absent: false
// containsValue 12: true
// containsValue 34: false
// remove equal key: true
// remove again: false
// size after remove: 2
// key row sum: 8
// values count/sum: 2/99
// toArray length: 2
// iterator count: 2
// size after putAll: 3
// get after putAll overwrite: 1
// hashCode stable: true
// size after clear: 0
// empty after clear: true
// == CellKey (synthesized equals/hashCode, native shape store) ==
// empty at start: true
// put previous is null: true
// put equal key previous: 34
// size: 3
// get equal key: 43
// get absent is null: true
// containsKey equal key: true
// containsKey absent: false
// containsValue 12: true
// containsValue 34: false
// remove equal key: true
// remove again: false
// size after remove: 2
// key row sum: 8
// values count/sum: 2/99
// toArray length: 2
// iterator count: 2
// size after putAll: 3
// get after putAll overwrite: 1
// hashCode stable: true
// size after clear: 0
// empty after clear: true
