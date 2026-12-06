// MYT-582: List.add(int index, T item) beside Collection.add(T item), told
// apart by arity only. On a List<Int>, add(5) appends (the 1-arity form,
// never the 2-arity one) and add(0, 5) inserts at the front. Through class
// and interface receivers, for ArrayList and LinkedList. (The older names
// insert and LinkedList.addAt were removed by MYT-583.)
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

function exercise(string name, List<Int> xs): void {
    xs.add(5);
    xs.add(0, 1);
    xs.add(new Int(9));
    xs.add(1, new Int(3));
    xs.add(xs.size(), 7);
    print(name + ": " + xs.toString() + " size " + xs.size());
}

exercise("ArrayList via List", new ArrayList<Int>());
exercise("LinkedList via List", new LinkedList<Int>());

ArrayList<Int> a = new ArrayList<Int>();
a.add(5);
a.add(0, 4);
bool appended = a.add(6);
print("ArrayList class receiver: " + a.toString() + " " + appended);

LinkedList<Int> l = new LinkedList<Int>();
l.add(2);
l.add(0, 1);
l.add(2, new Int(3));
l.add(3, new Int(4));
print("LinkedList class receiver: " + l.toString());

// Expected output:
// ArrayList via List: [1, 3, 5, 9, 7] size 5
// LinkedList via List: [1, 3, 5, 9, 7] size 5
// ArrayList class receiver: [4, 5, 6] true
// LinkedList class receiver: [1, 2, 3, 4]
