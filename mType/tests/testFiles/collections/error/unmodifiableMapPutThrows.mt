// MYT-588: put on an unmodifiable map view throws UnsupportedOperationException.
import * from "../../lib/utils/Maps.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

HashMap<String, Int> base = new HashMap<String, Int>();
Map<String, Int> view = Maps::unmodifiable<String, Int>(base);
view.put("a", 1);
print("unreachable");

// Expected error: UnsupportedOperationException: UnmodifiableMap.put: the map is read-only
