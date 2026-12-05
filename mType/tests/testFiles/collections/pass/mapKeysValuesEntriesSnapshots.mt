// MYT-575: keys(), values() and entries() return List snapshots: later changes
// to the map do not change them, and changing them does not change the map.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/MapEntry.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Map<String, Int> m = new HashMap<String, Int>();
m.put(new String("a"), new Int(1));
List<String> ks = m.keys();
List<Int> vs = m.values();
List<MapEntry<String, Int>> es = m.entries();
m.put(new String("b"), new Int(2));
m.remove(new String("a"));
print("snapshot sizes: " + ks.size() + " " + vs.size() + " " + es.size());
print("snapshot content: " + ks.get(0) + "=" + vs.get(0).getValue() + ", entry " + es.get(0).getKey() + "=" + es.get(0).getValue().getValue());
ks.clear();
print("map unchanged by list change: " + m.size() + " " + m.toString());
print("fresh keys: " + m.keys().toString());

// Expected output:
// snapshot sizes: 1 1 1
// snapshot content: a=1, entry a=1
// map unchanged by list change: 1 {b=2}
// fresh keys: [b]
