// MYT-574: subList(from, to) returns a new list of the same kind with the
// elements in [from, to): a copy, not a view. Changing either list afterwards
// does not change the other. An empty range gives an empty list.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

function exercise(string name, List<Int> xs): void {
    for (int i = 0; i < 6; i++) {
        xs.add(new Int(i * 10));
    }
    List<Int> part = xs.subList(1, 4);
    print(name + " subList(1, 4): " + part.toString());
    part.set(0, new Int(-1));
    xs.set(2, new Int(-2));
    print(name + " after changes: original " + xs.toString() + ", copy " + part.toString());
    print(name + " empty range: " + xs.subList(3, 3).toString() + ", whole: " + xs.subList(0, xs.size()).size());
}

exercise("ArrayList", new ArrayList<Int>());
exercise("LinkedList", new LinkedList<Int>());

ArrayList<Int> al = new ArrayList<Int>();
al.add(new Int(1));
al.add(new Int(2));
List<Int> copy = al.subList(0, 2);
print("class receiver, same kind: " + (copy isClassOf ArrayList));

// Expected output:
// ArrayList subList(1, 4): [10, 20, 30]
// ArrayList after changes: original [0, 10, -2, 30, 40, 50], copy [-1, 20, 30]
// ArrayList empty range: [], whole: 6
// LinkedList subList(1, 4): [10, 20, 30]
// LinkedList after changes: original [0, 10, -2, 30, 40, 50], copy [-1, 20, 30]
// LinkedList empty range: [], whole: 6
// class receiver, same kind: true
