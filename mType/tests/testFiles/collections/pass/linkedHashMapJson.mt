// MYT-585 AC7: LinkedHashMap and LinkedHashSet round-trip through JSON. They
// are not collections the runtime knows by name, so they serialise as plain
// objects (the key index, a HashMap, plus the insertion-ordered arrays) and
// deserialise to equal collections with the same order that keep working.
import * from "../../lib/json/Json.mt";
import * from "../../lib/collections/LinkedHashMap.mt";
import * from "../../lib/collections/LinkedHashSet.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

LinkedHashMap<String, Int> m = new LinkedHashMap<String, Int>();
m.put("zeta", 1);
m.put("alpha", 2);
m.put("mid", 3);
m.remove("alpha");
m.put("alpha", 4);
LinkedHashMap<String, Int> r = Json::deserializeAs(Json::serialize(m), "LinkedHashMap");
print("map restored " + r.toString() + " equal " + r.equals(m) + " get(mid)=" + r.get("mid"));
r.put("new", 9);
r.remove("zeta");
print("still ordered after use " + r.toString());

LinkedHashSet<Int> s = new LinkedHashSet<Int>();
s.add(3);
s.add(1);
s.add(2);
LinkedHashSet<Int> rs = Json::deserializeAs(Json::serialize(s), "LinkedHashSet");
rs.add(0);
print("set restored then add " + rs.toString() + " contains 1 " + rs.contains(1));

// Expected output:
// map restored {zeta=1, mid=3, alpha=4} equal true get(mid)=3
// still ordered after use {mid=3, alpha=4, new=9}
// set restored then add [3, 1, 2, 0] contains 1 true
