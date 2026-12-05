// Error (MYT-571): a null key throws IllegalArgumentException. String keys run
// on the native store, which declines a null key so the HashMap.mt body throws
// the same exception as a user-class-keyed map.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Map<String, Int> m = new HashMap<String, Int>();
m.put(new String("a"), new Int(1));
m.put(null, new Int(2));
print("should not reach");
