// MYT-588: Sets::of builds an unmodifiable set in item order (a LinkedHashSet
// underneath) and rejects a duplicate item; Sets::copyOf drops duplicates;
// Sets::unmodifiable is a live read-only view.
import * from "../../lib/utils/Sets.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/UnsupportedOperationException.mt";

Set<Int> s = Sets::of<Int>([5, 1, 3]);
print("of: " + s.toString() + " contains 3 " + s.contains(3) + " union " + s.union(Sets::of<Int>([9])).toString());
try {
    Sets::of<Int>([1, 2, 1]);
} catch (IllegalArgumentException e) {
    print(e.getMessage());
}
HashSet<Int> src = new HashSet<Int>();
src.add(4);
Set<Int> view = Sets::unmodifiable<Int>(src);
src.add(6);
print("view sees later adds: " + view.size() + " contains 6 " + view.contains(6));
try {
    view.remove(4);
} catch (UnsupportedOperationException e) {
    print(e.getMessage());
}
print("empty: " + Sets::empty<Int>().isEmpty());

// Expected output:
// of: [5, 1, 3] contains 3 true union [5, 1, 3, 9]
// Sets.of: duplicate element 1
// view sees later adds: 2 contains 6 true
// UnmodifiableSet.remove: the set is read-only
// empty: true
