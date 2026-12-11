// MYT-574: a forEach lambda mutates captured locals (a counter and a running
// string), and runs hot enough to be compiled; totals match the cold arithmetic.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
for (int i = 1; i <= 10; i++) {
    xs.add(new Int(i));
}
int count = 0;
int sum = 0;
string seen = "";
xs.forEach(x -> {
    count = count + 1;
    sum = sum + x.getValue();
    if (x.getValue() <= 3) {
        seen = seen + x.getValue();
    }
});
print("count " + count + ", sum " + sum + ", first three " + seen);

Collection<Int> set = new HashSet<Int>();
set.addAll(xs.toArray());
int total = 0;
for (int round = 0; round < 500; round++) {
    set.forEach(x -> { total = total + x.getValue(); });
}
print("hot total " + total);

// Expected output:
// count 10, sum 55, first three 123
// hot total 27500
