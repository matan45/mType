// Error (MYT-571): dequeue() on an empty queue throws NoSuchElementException.
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/primitives/Int.mt";

ArrayQueue<Int> q = new ArrayQueue<Int>();
q.dequeue();
print("should not reach");
