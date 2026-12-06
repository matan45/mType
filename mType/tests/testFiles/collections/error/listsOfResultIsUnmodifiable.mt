// MYT-588 AC2: Lists::of returns an unmodifiable list, as Java's List.of.
import * from "../../lib/utils/Lists.mt";
import * from "../../lib/primitives/Int.mt";

List<Int> xs = Lists::of<Int>([1, 2]);
xs.removeAt(0);
print("unreachable");

// Expected error: UnsupportedOperationException: UnmodifiableList.removeAt: the list is read-only
