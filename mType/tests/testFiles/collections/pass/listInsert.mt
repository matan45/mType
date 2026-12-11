// MYT-574 / MYT-583: List.add(index, item) (was insert) shifts later elements
// right; index size() appends, index 0 prepends. ArrayList grows when full.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

function exercise(string name, List<Int> xs): void {
    xs.add(0, new Int(2));
    xs.add(0, new Int(1));
    xs.add(2, new Int(4));
    xs.add(2, new Int(3));
    xs.add(xs.size(), new Int(5));
    print(name + ": " + xs.toString() + " size " + xs.size());
}

exercise("ArrayList via List", new ArrayList<Int>());
exercise("LinkedList via List", new LinkedList<Int>());

ArrayList<Int> small = new ArrayList<Int>(1);
for (int i = 0; i < 5; i++) {
    small.add(0, new Int(i));
}
print("ArrayList grows on insert: " + small.toString());

LinkedList<Int> ll = new LinkedList<Int>();
ll.add(0, new Int(8));
ll.add(1, new Int(9));
print("LinkedList add(index, item): " + ll.toString());

// Expected output:
// ArrayList via List: [1, 2, 3, 4, 5] size 5
// LinkedList via List: [1, 2, 3, 4, 5] size 5
// ArrayList grows on insert: [4, 3, 2, 1, 0]
// LinkedList add(index, item): [8, 9]
