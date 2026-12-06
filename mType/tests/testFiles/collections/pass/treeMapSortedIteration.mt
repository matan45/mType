// MYT-587 AC2/AC7: a TreeMap iterates in key order whatever the insertion
// order, with Int and String keys, through the class and a Map<K, V>
// receiver: for-each, getKeys/getValues, keys/values/entries, stream and
// toString agree. A TreeMap equals a HashMap with the same content (AC6).
import * from "../../lib/collections/TreeMap.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/MapEntry.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

TreeMap<Int, String> byInt = TreeMap::natural<Int, String>();
int[] input = [42, 7, 99, 1, 64, 3];
for (int k : input) { byInt.put(k, "v" + k); }
string line = "";
for (Int k : byInt) { line = line + k + " "; }
print("Int for-each: " + line);
print("Int toString: " + byInt.toString());
String[] values = byInt.getValues();
print("getValues first " + values[0] + " last " + values[values.length - 1]);

Map<String, Int> byName = TreeMap::natural<String, Int>();
byName.put("zeta", 1);
byName.put("alpha", 2);
byName.put("mid", 3);
print("String keys(): " + byName.keys().toString() + " values(): " + byName.values().toString());
string entries = "";
for (MapEntry<String, Int> e : byName.entries()) { entries = entries + e.getKey() + "=" + e.getValue() + ";"; }
print("entries(): " + entries);
Int[] big = byInt.stream().filter(k -> k.getValue() > 5).toArray();
print("stream filter > 5: " + big.length + " first " + big[0]);

HashMap<String, Int> same = new HashMap<String, Int>();
same.put("mid", 3);
same.put("zeta", 1);
same.put("alpha", 2);
print("equals HashMap: " + byName.equals(same) + " " + same.equals(byName) + " hash alike " + (byName.hashCode() == same.hashCode()));

// Expected output:
// Int for-each: 1 3 7 42 64 99
// Int toString: {1=v1, 3=v3, 7=v7, 42=v42, 64=v64, 99=v99}
// getValues first v1 last v99
// String keys(): [alpha, mid, zeta] values(): [2, 3, 1]
// entries(): alpha=2;mid=3;zeta=1;
// stream filter > 5: 4 first 7
// equals HashMap: true true hash alike true
