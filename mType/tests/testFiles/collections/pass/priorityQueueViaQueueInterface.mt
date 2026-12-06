// MYT-586: a PriorityQueue is a Queue<T>; through the Queue<T> receiver
// enqueue/dequeue/peek follow the comparator, and the same code that drains
// an ArrayDeque in FIFO order drains it in priority order.
import * from "../../lib/collections/PriorityQueue.mt";
import * from "../../lib/collections/ArrayDeque.mt";
import * from "../../lib/interfaces/Queue.mt";
import * from "../../lib/primitives/Int.mt";

function drain(string name, Queue<Int> q): void {
    int[] input = [4, 1, 3, 2];
    for (int x : input) { q.enqueue(x); }
    string out = "front " + q.peek() + ":";
    while (q.peekOrNull() != null) { out = out + " " + q.dequeue(); }
    print(name + " " + out);
}

drain("PriorityQueue", PriorityQueue::natural<Int>());
drain("ArrayDeque", new ArrayDeque<Int>());

// Expected output:
// PriorityQueue front 1: 1 2 3 4
// ArrayDeque front 4: 4 1 3 2
