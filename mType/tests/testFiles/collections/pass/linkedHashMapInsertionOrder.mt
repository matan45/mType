// MYT-585 AC2/AC8: LinkedHashMap iterates in insertion order with Int, String
// and user-class keys, through the class receiver and a Map<K, V> receiver:
// for-each, getKeys/getValues/toArray, keys()/values()/entries(), stream()
// and toString agree.
import * from "../../lib/collections/LinkedHashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/MapEntry.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class GridKey {
    int row;
    int col;
    constructor(int row, int col) { this.row = row; this.col = col; }
    public function hashCode(): int { return this.row * 31 + this.col; }
    public function equals(GridKey other): bool { return this.row == other.row && this.col == other.col; }
    public function toString(): string { return "(" + this.row + "," + this.col + ")"; }
}

LinkedHashMap<Int, String> byInt = new LinkedHashMap<Int, String>();
int[] order = [42, 7, 99, 1, 64, 3];
for (int k : order) { byInt.put(k, "v" + k); }
string line = "";
for (Int k : byInt) { line = line + k + " "; }
print("Int for-each: " + line);
print("Int toString: " + byInt.toString());
Int[] ks = byInt.getKeys();
String[] vs = byInt.getValues();
print("getKeys first " + ks[0] + " last " + ks[5] + ", getValues first " + vs[0] + " last " + vs[5]);

Map<String, Int> byName = new LinkedHashMap<String, Int>();
byName.put("zeta", 1);
byName.put("alpha", 2);
byName.put("mid", 3);
print("String keys(): " + byName.keys().toString() + " values(): " + byName.values().toString());
string entries = "";
for (MapEntry<String, Int> e : byName.entries()) { entries = entries + e.getKey() + "=" + e.getValue() + ";"; }
print("entries(): " + entries);

LinkedHashMap<GridKey, Int> grid = new LinkedHashMap<GridKey, Int>();
grid.put(new GridKey(5, 5), 1);
grid.put(new GridKey(0, 1), 2);
grid.put(new GridKey(2, 0), 3);
print("user keys: " + grid.toString() + " get(0,1)=" + grid.get(new GridKey(0, 1)));
Int[] streamed = byInt.stream().filter(k -> k.getValue() > 5).toArray();
string s = "";
for (Int k : streamed) { s = s + k + " "; }
print("stream filter > 5: " + s);

// Expected output:
// Int for-each: 42 7 99 1 64 3
// Int toString: {42=v42, 7=v7, 99=v99, 1=v1, 64=v64, 3=v3}
// getKeys first 42 last 3, getValues first v42 last v3
// String keys(): [zeta, alpha, mid] values(): [1, 2, 3]
// entries(): zeta=1;alpha=2;mid=3;
// user keys: {(5,5)=1, (0,1)=2, (2,0)=3} get(0,1)=2
// stream filter > 5: 42 7 99 64
