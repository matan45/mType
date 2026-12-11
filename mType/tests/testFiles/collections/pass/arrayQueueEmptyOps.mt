// Test: ArrayQueue.dequeue() and ArrayQueue.peek() on an empty queue throw
// NoSuchElementException (MYT-571; they used to return null). The queue stays
// usable after a failed call.
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";

function main(): void {
    ArrayQueue<Int> q = new ArrayQueue<Int>();
    print("empty: " + q.isEmpty());
    print("size: " + q.size());

    try {
        q.dequeue();
        print("dequeue empty: no throw");
    } catch (NoSuchElementException e) {
        print("dequeue empty throws: " + e.getMessage());
    }

    try {
        q.peek();
        print("peek empty: no throw");
    } catch (NoSuchElementException e) {
        print("peek empty throws: " + e.getMessage());
    }

    q.enqueue(new Int(5));
    Int d2 = q.dequeue();
    print("dequeue after enqueue: " + d2.getValue());

    try {
        q.dequeue();
        print("dequeue empty again: no throw");
    } catch (NoSuchElementException e) {
        print("dequeue empty again throws: " + e.getMessage());
    }
    print("size: " + q.size());
}
main();

// Expected output:
// empty: true
// size: 0
// dequeue empty throws: ArrayQueue.dequeue: queue is empty
// peek empty throws: ArrayQueue.peek: queue is empty
// dequeue after enqueue: 5
// dequeue empty again throws: ArrayQueue.dequeue: queue is empty
// size: 0
