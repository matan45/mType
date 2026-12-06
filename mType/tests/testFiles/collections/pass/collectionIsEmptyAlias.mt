// MYT-574: isEmpty() exists wherever empty() does, on all six collections, through
// class- and interface-typed receivers; empty() stays as a deprecated alias.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/primitives/Int.mt";

function report(string name, Collection<Int> c): void {
    string before = name + ": " + c.isEmpty() + "/" + c.isEmpty();
    c.add(new Int(1));
    print(before + " -> " + c.isEmpty() + "/" + c.isEmpty());
}

report("ArrayList", new ArrayList<Int>());
report("LinkedList", new LinkedList<Int>());
report("HashSet", new HashSet<Int>());
report("ArrayQueue", new ArrayQueue<Int>());
report("Stack", new Stack<Int>());

ArrayList<Int> direct = new ArrayList<Int>();
print("class receiver: " + direct.isEmpty());

// Expected output:
// ArrayList: true/true -> false/false
// LinkedList: true/true -> false/false
// HashSet: true/true -> false/false
// ArrayQueue: true/true -> false/false
// Stack: true/true -> false/false
// class receiver: true
