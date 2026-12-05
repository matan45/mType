// MYT-570: HashMap streams give the same answers for every key kind.
// One generic scenario runs against five collections with the same logical
// content (ids 0..5 stored, id 6 never stored). GridKey and PinKey run the
// .mt bodies; Int, String and CellKey get the native store. GridKey runs
// first so a script-path collection warms the shared call sites.
// Covered: stream (keys), streamValues, streamEntries with count, filter,
// map + toArray, anyMatch / allMatch / noneMatch and forEach.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/interfaces/MapEntry.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/functional/Predicate.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/functional/Consumer.mt";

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

// Values are 10 * id + 1: 1, 11, 21, 31, 41, 51 (sum 156, pairing 565).
function <K> streams(K[] ks): void {
    HashMap<K, Int> m = new HashMap<K, Int>();
    for (int i = 0; i < 6; i++) {
        m.put(ks[i], new Int(10 * i + 1));
    }
    print("stream count: " + m.stream().count());
    print("stream even ids: " + m.stream().filter(k -> idOf<K>(ks, k) % 2 == 0).count());
    print("stream anyMatch id 5: " + m.stream().anyMatch(k -> idOf<K>(ks, k) == 5));
    print("stream allMatch known id: " + m.stream().allMatch(k -> idOf<K>(ks, k) >= 0));
    print("stream noneMatch absent key: " + m.stream().noneMatch(k -> k.equals(ks[6])));

    print("streamValues count: " + m.streamValues().count());
    print("streamValues over 20: " + m.streamValues().filter(v -> v.getValue() > 20).count());
    Stream<Int> doubled = m.streamValues().map(v -> new Int(v.getValue() * 2));
    Int[] doubledValues = doubled.toArray();
    int doubledSum = 0;
    for (Int v : doubledValues) {
        doubledSum = doubledSum + v.getValue();
    }
    print("streamValues doubled sum: " + doubledSum);

    print("streamEntries count: " + m.streamEntries().count());
    int pairing = 0;
    m.streamEntries().forEach(e -> {
        pairing = pairing + idOf<K>(ks, e.getKey()) * e.getValue().getValue();
        return;
    });
    print("streamEntries pairing: " + pairing);
}

function main(): void {
    print("== Grid ==");
    streams<GridKey>(gridKeys());
    print("== Int ==");
    streams<Int>(intKeys());
    print("== String ==");
    streams<String>(stringKeys());
    print("== Cell ==");
    streams<CellKey>(cellKeys());
    print("== Pin ==");
    streams<PinKey>(pinKeys());
}
main();

// Expected output: under each of the five headers (== Grid ==, == Int ==,
// == String ==, == Cell ==, == Pin ==) the same lines:
// stream count: 6
// stream even ids: 3
// stream anyMatch id 5: true
// stream allMatch known id: true
// stream noneMatch absent key: true
// streamValues count: 6
// streamValues over 20: 4
// streamValues doubled sum: 312
// streamEntries count: 6
// streamEntries pairing: 565
