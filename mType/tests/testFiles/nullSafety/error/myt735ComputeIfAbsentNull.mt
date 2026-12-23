// MYT-735: a lambda gives no null where the method returns a non-null type.
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
Map<Int, Int> m = new HashMap<Int, Int>();
m.computeIfAbsent(1, k -> null);
