// Error: ArrayQueue.dequeue() on an empty queue throws NoSuchElementException
// (MYT-571); before MYT-571 it returned null and the dereference below threw.
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/primitives/Int.mt";

ArrayQueue<Int> q = new ArrayQueue<Int>();
Int v = q.dequeue();
int x = v.getValue();
print("should not reach: " + x);
