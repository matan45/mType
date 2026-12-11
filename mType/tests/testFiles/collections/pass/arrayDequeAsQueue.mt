// MYT-584: ArrayDeque as a FIFO queue: enqueue/add at the rear, dequeue/peek
// at the front, through the class receiver and a Queue<T> receiver.
import * from "../../lib/collections/ArrayDeque.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/interfaces/Queue.mt";

ArrayDeque<Int> d = new ArrayDeque<Int>();
d.enqueue(1);
d.add(2);
d.enqueue(3);
print("peek " + d.peek() + ", dequeue " + d.dequeue() + ", then " + d.toString());

Queue<Int> q = new ArrayDeque<Int>();
for (int i = 0; i < 20; i++) {
    q.enqueue(i);
    if (i % 3 == 2) { q.dequeue(); }
}
print("queue size " + q.size() + " front " + q.peek() + " " + (q.peekOrNull() != null));
string order = "";
while (!q.isEmpty()) { order = order + q.dequeue() + " "; }
print(order);

// Expected output:
// peek 1, dequeue 1, then [2, 3]
// queue size 14 front 6 true
// 6 7 8 9 10 11 12 13 14 15 16 17 18 19
