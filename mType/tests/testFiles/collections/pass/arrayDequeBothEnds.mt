// MYT-584: ArrayDeque adds, removes and peeks at both ends; the ...OrNull
// forms return null on an empty deque, and size/isEmpty/contains/remove work.
import * from "../../lib/collections/ArrayDeque.mt";
import * from "../../lib/primitives/Int.mt";

ArrayDeque<Int> d = new ArrayDeque<Int>();
print("empty: " + d.isEmpty() + " " + (d.peekFirstOrNull() == null) + " " + (d.peekLastOrNull() == null));
d.addLast(2);
d.addFirst(1);
d.addLast(3);
print(d.toString() + " first " + d.peekFirst() + " last " + d.peekLast() + " size " + d.size());
print("contains 2: " + d.contains(2) + ", contains 9: " + d.contains(9));
print("removeFirst " + d.removeFirst() + ", removeLast " + d.removeLast() + " -> " + d.toString());
d.addLast(4);
d.addLast(5);
print("remove 4: " + d.remove(4) + ", remove 9: " + d.remove(9) + " -> " + d.toString());
d.clear();
print("after clear: " + d.toString() + " " + d.isEmpty());

// Expected output:
// empty: true true true
// [1, 2, 3] first 1 last 3 size 3
// contains 2: true, contains 9: false
// removeFirst 1, removeLast 3 -> [2]
// remove 4: true, remove 9: false -> [2, 5]
// after clear: [] true
