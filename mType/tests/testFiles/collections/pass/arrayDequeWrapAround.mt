// MYT-584: the ring wraps. After removing from the front the rear writes reach
// slot 0 again (head > rear); iteration, toArray and toString still run front
// to rear, and addFirst on an empty deque wraps head backwards to the last slot.
import * from "../../lib/collections/ArrayDeque.mt";
import * from "../../lib/primitives/Int.mt";

ArrayDeque<Int> d = new ArrayDeque<Int>();
for (int i = 0; i < 6; i++) { d.addLast(i); }
for (int i = 0; i < 5; i++) { d.removeFirst(); }
for (int i = 6; i < 12; i++) { d.addLast(i); }
string line = "";
for (Int x : d) { line = line + x + " "; }
print("iterated: " + line);
Int[] arr = d.toArray();
print("toArray: " + arr.length + " first " + arr[0] + " last " + arr[arr.length - 1]);
print("toString: " + d.toString());

ArrayDeque<Int> back = new ArrayDeque<Int>();
back.addFirst(1);
back.addFirst(0);
back.addLast(2);
print("addFirst wraps: " + back.toString() + " peekFirst " + back.peekFirst());

// Expected output:
// iterated: 5 6 7 8 9 10 11
// toArray: 7 first 5 last 11
// toString: [5, 6, 7, 8, 9, 10, 11]
// addFirst wraps: [0, 1, 2] peekFirst 0
