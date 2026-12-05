// MYT-575: putIfAbsent stores only when the key is absent and returns the value
// that was there (V?), or null when there was none.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

function show(Int? v): string {
    if (v == null) { return "null"; }
    return "" + v.getValue();
}

Map<String, Int> m = new HashMap<String, Int>();
print("first: " + show(m.putIfAbsent(new String("k"), new Int(1))));
print("second: " + show(m.putIfAbsent(new String("k"), new Int(2))));
print("value kept: " + m.get(new String("k")).getValue() + ", size " + m.size());

HashMap<Int, Int> n = new HashMap<Int, Int>();
n.putIfAbsent(new Int(7), new Int(70));
n.putIfAbsent(new Int(7), new Int(71));
n.putIfAbsent(new Int(8), new Int(80));
print("Int keys: 7 -> " + n.get(new Int(7)).getValue() + ", 8 -> " + n.get(new Int(8)).getValue() + ", size " + n.size());

// Expected output:
// first: null
// second: 1
// value kept: 1, size 1
// Int keys: 7 -> 70, 8 -> 80, size 2
