// MYT-585 AC3: putting an existing key keeps its position and returns the old
// value; removing a key and putting it again moves it to the end.
import * from "../../lib/collections/LinkedHashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Map<String, Int> m = new LinkedHashMap<String, Int>();
m.put("a", 1);
m.put("b", 2);
m.put("c", 3);
Int old = m.put("a", 10);
print("re-put a returns " + old + ": " + m.toString());
m.remove("b");
m.put("b", 20);
print("remove + put b moves it last: " + m.toString());
print("putIfAbsent c: " + m.putIfAbsent("c", 99) + ", merge a: " + m.merge("a", 5, (x, y) -> x + y) + " -> " + m.toString());

// Expected output:
// re-put a returns 1: {a=10, b=2, c=3}
// remove + put b moves it last: {a=10, c=3, b=20}
// putIfAbsent c: 3, merge a: 15 -> {a=15, c=3, b=20}
