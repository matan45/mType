// MYT-735: an interface parameter of a non-null type argument takes no null.
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
Map<String, Int> m = new HashMap<String, Int>();
m.put(null, new Int(1));
