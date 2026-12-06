// MYT-587 AC9: a TreeMap does not round-trip through JSON: its comparator is
// a function value, so Json.serialize throws UnsupportedOperationException.
import * from "../../lib/json/Json.mt";
import * from "../../lib/collections/TreeMap.mt";
import * from "../../lib/primitives/Int.mt";

TreeMap<Int, Int> m = TreeMap::natural<Int, Int>();
m.put(1, 2);
print(Json::serialize(m));

// Expected error: UnsupportedOperationException: Json.serialize: a function value (field 'comparator' of 'TreeMap') cannot be represented in JSON
