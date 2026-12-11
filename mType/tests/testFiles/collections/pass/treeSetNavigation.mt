// MYT-587 AC8: TreeSet first/last/floor/ceiling/lower/higher through a
// SortedSet<T> receiver, including the null answers past either end; and a
// set of 2000 ascending elements stays balanced.
import * from "../../lib/collections/TreeSet.mt";
import * from "../../lib/interfaces/SortedSet.mt";
import * from "../../lib/primitives/Int.mt";

function show(Int? k): string {
    if (k == null) { return "null"; }
    return "" + k;
}

SortedSet<Int> s = TreeSet::natural<Int>();
int[] xs = [40, 10, 30, 20, 50];
for (int x : xs) { s.add(x); }
print("first " + s.first() + " last " + s.last());
print("floor 25->" + show(s.floor(25)) + " ceiling 25->" + show(s.ceiling(25)) + " lower 10->" + show(s.lower(10)) + " higher 50->" + show(s.higher(50)) + " higher 10->" + show(s.higher(10)));
TreeSet<Int> big = TreeSet::natural<Int>();
for (int i = 0; i < 2000; i = i + 1) { big.add(i); }
print("2000 ascending: height " + big.height() + " first " + big.first() + " last " + big.last());

// Expected output:
// first 10 last 50
// floor 25->20 ceiling 25->30 lower 10->null higher 50->null higher 10->20
// 2000 ascending: height 11 first 0 last 1999
