// Error (MYT-571): QueueIterator (ArrayQueue) next() past the end throws NoSuchElementException.
// Before MYT-571 it printed an error and returned null, and this fixture
// passed only because the script then dereferenced the null.
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

ArrayQueue<Int> q = new ArrayQueue<Int>();
q.enqueue(new Int(10));
q.enqueue(new Int(20));

Iterator<Int> iter = q.iterator();
iter.next();
iter.next();
iter.next();
print("should not reach");
