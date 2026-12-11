// MYT-570: containsValue compares values with V.equals for every key kind
// (acceptance 3). Before MYT-570 the native store compared values itself:
// it ignored a hand-written equals (Label, Tag) and missed an Int box that
// came from another map's getKeys(); and the HashMap.mt body never matched
// a value class without equals (Money).
// One generic scenario runs against five collections with the same logical
// content (ids 0..5 stored, id 6 never stored). GridKey and PinKey run the
// .mt bodies; Int, String and CellKey get the native store. GridKey runs
// first so a script-path collection warms the shared call sites.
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

// Value classes for the values (MYT-570 acceptance 3).
// A value class without equals: compared field by field (default Object.equals).
value class Money {
    int cents;
    constructor(int cents) { this.cents = cents; }
}

// A value class whose hand-written equals ignores `note`.
value class Tag {
    int id;
    int note;
    constructor(int id, int note) { this.id = id; this.note = note; }
    public function equals(Tag other): bool { return this.id == other.id; }
    public function hashCode(): int { return this.id; }
}

// A plain class with int fields only: synthesized equals/hashCode.
class Point2 {
    int x;
    int y;
    constructor(int x, int y) { this.x = x; this.y = y; }
}

// A plain class whose hand-written equals ignores `note`.
class Label {
    int id;
    int note;
    constructor(int id, int note) { this.id = id; this.note = note; }
    public function equals(Label other): bool { return this.id == other.id; }
    public function hashCode(): int { return this.id; }
}

function <K, V> probe(string label, K[] ks, V[] stored, V[] equalProbes, V[] absentProbes): void {
    HashMap<K, V> m = new HashMap<K, V>();
    for (int i = 0; i < stored.length; i++) {
        m.put(ks[i], stored[i]);
    }
    int found = 0;
    for (V p : equalProbes) {
        if (m.containsValue(p)) {
            found = found + 1;
        }
    }
    int foundAbsent = 0;
    for (V p : absentProbes) {
        if (m.containsValue(p)) {
            foundAbsent = foundAbsent + 1;
        }
    }
    print(label + ": equal values found " + found + "/" + equalProbes.length +
          ", absent values found " + foundAbsent + "/" + absentProbes.length);
}

function <K> matrix(K[] ks): void {
    Money[] money = [new Money(5), new Money(300), new Money(-7)];
    Money[] moneyEqual = [new Money(5), new Money(-7)];
    Money[] moneyAbsent = [new Money(6)];
    probe<K, Money>("Money (value class, default equals)", ks, money, moneyEqual, moneyAbsent);

    Tag[] tags = [new Tag(1, 10), new Tag(2, 20)];
    Tag[] tagEqual = [new Tag(1, 99), new Tag(2, 20)];
    Tag[] tagAbsent = [new Tag(3, 10)];
    probe<K, Tag>("Tag (value class, own equals)", ks, tags, tagEqual, tagAbsent);

    Point2[] points = [new Point2(1, 2), new Point2(3, 4)];
    Point2[] pointEqual = [new Point2(1, 2), new Point2(3, 4)];
    Point2[] pointAbsent = [new Point2(2, 1)];
    probe<K, Point2>("Point2 (class, synthesized equals)", ks, points, pointEqual, pointAbsent);

    Label[] labels = [new Label(1, 10), new Label(2, 20)];
    Label[] labelEqual = [new Label(1, 99)];
    Label[] labelAbsent = [new Label(5, 10)];
    probe<K, Label>("Label (class, own equals)", ks, labels, labelEqual, labelAbsent);

    // Int boxes made three ways: new Int(n), a native store's getKeys() (5
    // comes from the box cache) and array-literal boxing.
    HashMap<Int, Int> boxSource = new HashMap<Int, Int>();
    boxSource.put(new Int(5), new Int(0));
    boxSource.put(new Int(300), new Int(0));
    Int[] fromStore = boxSource.getKeys();
    Int[] literals = [5, -7];
    Int[] ints = [new Int(5), new Int(300), new Int(-7)];
    Int[] intEqual = [fromStore[0], fromStore[1], literals[0], literals[1]];
    Int[] intAbsent = [new Int(6), new Int(301)];
    probe<K, Int>("Int (from new, a store and literals)", ks, ints, intEqual, intAbsent);
}

function main(): void {
    print("== Grid ==");
    matrix<GridKey>(gridKeys());
    print("== Int ==");
    matrix<Int>(intKeys());
    print("== String ==");
    matrix<String>(stringKeys());
    print("== Cell ==");
    matrix<CellKey>(cellKeys());
    print("== Pin ==");
    matrix<PinKey>(pinKeys());
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// Money (value class, default equals): equal values found 2/2, absent values found 0/1
// Tag (value class, own equals): equal values found 2/2, absent values found 0/1
// Point2 (class, synthesized equals): equal values found 2/2, absent values found 0/1
// Label (class, own equals): equal values found 1/1, absent values found 0/1
// Int (from new, a store and literals): equal values found 4/4, absent values found 0/2
