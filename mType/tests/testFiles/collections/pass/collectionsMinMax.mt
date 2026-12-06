// MYT-588 AC6: Collections::min and max return T? (null for an empty
// collection) and the first among equals; frequency, reverse and fill.
import * from "../../lib/utils/Collections.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
int[] input = [4, 9, 2, 9, 2, 7];
for (int x : input) { xs.add(x); }
Int? lo = Collections::min<Int>(xs, (a, b) -> a.getValue() - b.getValue());
Int? hi = Collections::max<Int>(xs, (a, b) -> a.getValue() - b.getValue());
if (lo != null && hi != null) { print("min " + lo + " max " + hi); }
HashSet<Int> none = new HashSet<Int>();
Int? nothing = Collections::max<Int>(none, (a, b) -> a.getValue() - b.getValue());
print("empty max is null: " + (nothing == null));
print("frequency of 9: " + Collections::frequency<Int>(xs, 9) + ", of 5: " + Collections::frequency<Int>(xs, 5));
Collections::reverse<Int>(xs);
print("reversed " + xs.toString());
Collections::fill<Int>(xs, 0);
print("filled " + xs.toString());

// Expected output:
// min 2 max 9
// empty max is null: true
// frequency of 9: 2, of 5: 0
// reversed [7, 2, 9, 2, 9, 4]
// filled [0, 0, 0, 0, 0, 0]
