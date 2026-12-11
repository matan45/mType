// MYT-570: HashMap.hashCode() follows the content for every key kind.
// One generic scenario runs against five collections with the same logical
// content (ids 0..5 stored, id 6 never stored). GridKey and PinKey run the
// .mt bodies; Int, String and CellKey get the native store. GridKey runs
// first so a script-path collection warms the shared call sites.
// Rules: equal for equal content (other insertion order and capacity),
// different for different content, 0 when empty, non-zero when not.
// Hash values differ between key kinds, so only comparisons are printed.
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

function <K> filled(K[] ks, int capacity, bool reverse): HashMap<K, Int> {
    HashMap<K, Int> m = new HashMap<K, Int>(capacity);
    for (int j = 0; j < 6; j++) {
        int i = j;
        if (reverse) {
            i = 5 - j;
        }
        m.put(ks[i], new Int(10 * i + 1));
    }
    return m;
}

function <K> hashCodes(K[] ks): void {
    HashMap<K, Int> empty = new HashMap<K, Int>();
    print("empty map hashCode is 0: " + (empty.hashCode() == 0));
    HashMap<K, Int> a = filled<K>(ks, 32, false);
    HashMap<K, Int> b = filled<K>(ks, 4, true);
    print("non-empty hashCode is not 0: " + (a.hashCode() != 0));
    print("same content, other order and capacity: " + (a.hashCode() == b.hashCode()));
    print("stable: " + (a.hashCode() == a.hashCode()));

    HashMap<K, Int> c = filled<K>(ks, 32, false);
    c.put(ks[2], new Int(22));
    print("changed value differs: " + (c.hashCode() != a.hashCode()));
    c.put(ks[2], new Int(21));
    print("restored value equal: " + (c.hashCode() == a.hashCode()));
    c.remove(ks[5]);
    print("removed entry differs: " + (c.hashCode() != a.hashCode()));
    c.put(ks[5], new Int(51));
    print("re-put entry equal: " + (c.hashCode() == a.hashCode()));
    c.remove(ks[5]);
    c.put(ks[6], new Int(51));
    print("other key, same value differs: " + (c.hashCode() != a.hashCode()));
    c.clear();
    print("cleared hashCode is 0: " + (c.hashCode() == 0));
}

function main(): void {
    print("== Grid ==");
    hashCodes<GridKey>(gridKeys());
    print("== Int ==");
    hashCodes<Int>(intKeys());
    print("== String ==");
    hashCodes<String>(stringKeys());
    print("== Cell ==");
    hashCodes<CellKey>(cellKeys());
    print("== Pin ==");
    hashCodes<PinKey>(pinKeys());
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// empty map hashCode is 0: true
// non-empty hashCode is not 0: true
// same content, other order and capacity: true
// stable: true
// changed value differs: true
// restored value equal: true
// removed entry differs: true
// re-put entry equal: true
// other key, same value differs: true
// cleared hashCode is 0: true
