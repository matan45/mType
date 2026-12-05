// MYT-575: for-each over m.entries() through a Map-typed variable (entry
// iteration used to exist on HashMap only, as entryIterator()).
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/MapEntry.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Map<String, Int> m = new HashMap<String, Int>();
m.put(new String("x"), new Int(3));
m.put(new String("y"), new Int(4));
int total = 0;
int seen = 0;
for (MapEntry<String, Int> e : m.entries()) {
    total = total + e.getValue().getValue() * e.getKey().length();
    seen = seen + 1;
}
print("entries " + seen + ", weighted total " + total);
for (String k : m.keys()) {
    total = total + 1;
}
print("after keys loop: " + total);

// Expected output:
// entries 2, weighted total 7
// after keys loop: 9
