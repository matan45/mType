// MYT-586 AC3: dequeue on an empty PriorityQueue throws NoSuchElementException
// (peekOrNull is the null-returning form).
import * from "../../lib/collections/PriorityQueue.mt";
import * from "../../lib/primitives/Int.mt";

PriorityQueue<Int> pq = PriorityQueue::natural<Int>();
pq.enqueue(1);
pq.dequeue();
pq.dequeue();
print("unreachable");

// Expected error: NoSuchElementException: PriorityQueue.dequeue: queue is empty
