// MYT-586: PriorityQueue dequeues in comparator order (smallest first), peek
// shows the front without removing it, size/isEmpty/contains/clear work, and
// peekOrNull is null on an empty queue.
import * from "../../lib/collections/PriorityQueue.mt";
import * from "../../lib/primitives/Int.mt";

PriorityQueue<Int> pq = new PriorityQueue<Int>((a, b) -> a.getValue() - b.getValue());
print("empty: " + pq.isEmpty() + " peekOrNull null: " + (pq.peekOrNull() == null));
int[] input = [42, 7, 19, 3, 88, 1, 56];
for (int x : input) { pq.enqueue(x); }
print("size " + pq.size() + " peek " + pq.peek() + " contains 19: " + pq.contains(19) + " contains 2: " + pq.contains(2));
string out = "";
while (pq.size() > 2) { out = out + pq.dequeue() + " "; }
print("dequeued " + out + "left " + pq.size() + " peek " + pq.peek());
pq.clear();
print("after clear: " + pq.isEmpty());

// Expected output:
// empty: true peekOrNull null: true
// size 7 peek 1 contains 19: true contains 2: false
// dequeued 1 3 7 19 42 left 2 peek 56
// after clear: true
