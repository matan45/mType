// MYT-584: the ring grows while wrapped (head in the middle, the rear before
// it). Growth unrolls the ring, so order is kept and both ends keep working.
import * from "../../lib/collections/ArrayDeque.mt";
import * from "../../lib/primitives/Int.mt";

ArrayDeque<Int> d = new ArrayDeque<Int>();
for (int i = 0; i < 4; i++) { d.addLast(i); }
for (int i = 0; i < 3; i++) { d.removeFirst(); }
for (int i = 4; i < 8; i++) { d.addLast(i); }
for (int i = -1; i > -4; i = i - 1) { d.addFirst(i); }
print("before growth: " + d.toString() + " size " + d.size());
for (int i = 8; i < 30; i++) { d.addLast(i); }
d.addFirst(-4);
print("after growth: size " + d.size() + " first " + d.peekFirst() + " last " + d.peekLast());
string line = "";
while (!d.isEmpty()) {
    line = line + d.removeFirst() + ",";
}
print(line);

// Expected output:
// before growth: [-3, -2, -1, 3, 4, 5, 6, 7] size 8
// after growth: size 31 first -4 last 29
// -4,-3,-2,-1,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,
