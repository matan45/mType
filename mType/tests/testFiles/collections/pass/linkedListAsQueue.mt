// MYT-584: a LinkedList is a Queue<T> (Deque extends Queue). peek and
// peekOrNull are new on LinkedList; peek on an empty list throws
// NoSuchElementException, peekOrNull returns null.
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/Queue.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";
import * from "../../lib/primitives/Int.mt";

Queue<Int> q = new LinkedList<Int>();
for (int i = 1; i <= 4; i++) { q.enqueue(i * 10); }
print("peek " + q.peek() + ", dequeue " + q.dequeue() + ", size " + q.size());
LinkedList<Int> ll = new LinkedList<Int>();
print("empty peekOrNull is null: " + (ll.peekOrNull() == null));
try {
    ll.peek();
} catch (NoSuchElementException e) {
    print("peek on empty: " + e.getMessage());
}
ll.add(7);
print("class receiver peek " + ll.peek());

// Expected output:
// peek 10, dequeue 10, size 3
// empty peekOrNull is null: true
// peek on empty: LinkedList.peek: list is empty
// class receiver peek 7
