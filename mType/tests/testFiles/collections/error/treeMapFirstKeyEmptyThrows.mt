// MYT-587: firstKey on an empty TreeMap throws NoSuchElementException.
import * from "../../lib/collections/TreeMap.mt";
import * from "../../lib/primitives/Int.mt";

TreeMap<Int, Int> m = TreeMap::natural<Int, Int>();
m.put(1, 1);
m.remove(1);
print(m.firstKey());

// Expected error: NoSuchElementException: TreeMap.firstKey: map is empty
