// MYT-576: Int implements Comparable<Int>, so a list of Int sorts in natural
// order with Comparators::naturalOrder<Int>(), and Int isClassOf Comparable.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
int[] values = [5, -3, 12, 0, 5, 7, -20];
for (int i = 0; i < values.length; i++) {
    xs.add(new Int(values[i]));
}
xs.sort(Comparators::naturalOrder<Int>());
print("ascending: " + xs.toString());
Int one = new Int(1);
print("Int isClassOf Comparable: " + (one isClassOf Comparable));
Comparable<Int> c = new Int(4);
print("via Comparable<Int>: " + c.compareTo(new Int(9)) + " " + c.compareTo(new Int(4)) + " " + c.compareTo(new Int(-1)));

// Expected output:
// ascending: [-20, -3, 0, 5, 5, 7, 12]
// Int isClassOf Comparable: true
// via Comparable<Int>: -1 0 1
