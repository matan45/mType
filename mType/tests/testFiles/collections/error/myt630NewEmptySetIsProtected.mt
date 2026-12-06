// MYT-630 item 4: the set factory the set algebra uses is protected.
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/primitives/Int.mt";

HashSet<Int> set = new HashSet<Int>();
print(set.newEmptySet().size());
