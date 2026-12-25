// Error (MYT-571): a null key throws IllegalArgumentException. String keys run
// on the native store, which declines a null key so the HashMap.mt body throws
// the same exception as a user-class-keyed map. The null is a field nothing
// has set: `m.put(null, ...)` is a compile error (MYT-735).
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Map<String, Int> m = new HashMap<String, Int>();
m.put(new String("a"), new Int(1));
class Unset { public String key; }
m.put(new Unset().key, new Int(2));
print("should not reach");
