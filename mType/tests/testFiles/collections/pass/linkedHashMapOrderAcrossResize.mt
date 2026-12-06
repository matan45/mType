// MYT-585 AC2: insertion order survives growth of the order arrays, many
// removals (holes, then compaction) and growth of the index, with Int keys
// (native-store index) and user-class keys (script index).
import * from "../../lib/collections/LinkedHashMap.mt";
import * from "../../lib/primitives/Int.mt";

class GridKey {
    int row;
    int col;
    constructor(int row, int col) { this.row = row; this.col = col; }
    public function hashCode(): int { return this.row * 31 + this.col; }
    public function equals(GridKey other): bool { return this.row == other.row && this.col == other.col; }
}

// Keys inserted in a scrambled order: (i * 37) % 500 for i in 0..499.
LinkedHashMap<Int, Int> m = new LinkedHashMap<Int, Int>();
for (int i = 0; i < 500; i = i + 1) { m.put((i * 37) % 500, i); }
// Remove every key whose insertion index is not a multiple of 3.
for (int i = 0; i < 500; i = i + 1) {
    if (i % 3 != 0) { m.remove((i * 37) % 500); }
}
Int[] keys = m.getKeys();
bool inOrder = true;
for (int j = 0; j < keys.length; j = j + 1) {
    if (keys[j].getValue() != ((j * 3) * 37) % 500) { inOrder = false; }
}
print("Int keys left " + m.size() + " in insertion order: " + inOrder + " first " + keys[0] + " last " + keys[keys.length - 1]);
for (int i = 500; i < 600; i = i + 1) { m.put(i, i); }
Int[] after = m.getKeys();
print("after more puts: size " + m.size() + " tail " + after[after.length - 2] + "," + after[after.length - 1] + " get(37)=" + m.get(37));

LinkedHashMap<GridKey, Int> g = new LinkedHashMap<GridKey, Int>();
for (int i = 0; i < 200; i = i + 1) { g.put(new GridKey(i % 13, i), i); }
for (int i = 0; i < 200; i = i + 2) { g.remove(new GridKey(i % 13, i)); }
Int[] vals = g.getValues();
bool odd = true;
for (int j = 0; j < vals.length; j = j + 1) {
    if (vals[j].getValue() != 2 * j + 1) { odd = false; }
}
print("user keys left " + g.size() + " values in order: " + odd);

// Expected output:
// Int keys left 167 in insertion order: true first 0 last 426
// after more puts: size 267 tail 598,599 get(37)=null
// user keys left 100 values in order: true
