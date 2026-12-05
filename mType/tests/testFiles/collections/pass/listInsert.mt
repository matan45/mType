// MYT-574: List.insert(index, item) shifts later elements right; insert at
// size() appends, insert at 0 prepends. ArrayList grows when full.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

function exercise(string name, List<Int> xs): void {
    xs.insert(0, new Int(2));
    xs.insert(0, new Int(1));
    xs.insert(2, new Int(4));
    xs.insert(2, new Int(3));
    xs.insert(xs.size(), new Int(5));
    print(name + ": " + xs.toString() + " size " + xs.size());
}

exercise("ArrayList via List", new ArrayList<Int>());
exercise("LinkedList via List", new LinkedList<Int>());

ArrayList<Int> small = new ArrayList<Int>(1);
for (int i = 0; i < 5; i++) {
    small.insert(0, new Int(i));
}
print("ArrayList grows on insert: " + small.toString());

LinkedList<Int> ll = new LinkedList<Int>();
ll.addAt(0, new Int(8));
ll.insert(1, new Int(9));
print("LinkedList addAt alias: " + ll.toString());

// Expected output:
// ArrayList via List: [1, 2, 3, 4, 5] size 5
// LinkedList via List: [1, 2, 3, 4, 5] size 5
// ArrayList grows on insert: [4, 3, 2, 1, 0]
// LinkedList addAt alias: [8, 9]
