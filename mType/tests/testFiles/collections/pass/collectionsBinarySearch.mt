// MYT-588 AC5: Collections::binarySearch returns the index of the key in a
// sorted list, or -(insertion point) - 1 when absent; Collections::sort sorts
// in natural order first.
import * from "../../lib/utils/Collections.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
int[] input = [40, 10, 30, 20, 50];
for (int x : input) { xs.add(x); }
Collections::sort<Int>(xs);
print("sorted " + xs.toString());
string out = "";
int[] probes = [10, 30, 50, 5, 25, 55];
for (int p : probes) {
    out = out + p + "->" + Collections::binarySearch<Int>(xs, p, (a, b) -> a.getValue() - b.getValue()) + " ";
}
print(out);

// Expected output:
// sorted [10, 20, 30, 40, 50]
// 10->0 30->2 50->4 5->-1 25->-3 55->-6 
