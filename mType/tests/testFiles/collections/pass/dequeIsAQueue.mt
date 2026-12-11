// MYT-584 AC1: Deque<T> extends Queue<T>, so every Deque (ArrayDeque,
// LinkedList, Stack) can be held as a Queue<T> and as a Deque<T>. enqueue
// adds at the rear; dequeue, peek and peekOrNull work at the front.
import * from "../../lib/collections/ArrayDeque.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/interfaces/Queue.mt";
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/primitives/Int.mt";

function asQueue(string name, Queue<Int> q): void {
    q.enqueue(1);
    q.enqueue(2);
    q.enqueue(3);
    string first = "" + q.peek();
    string out = "";
    while (q.peekOrNull() != null) { out = out + q.dequeue() + " "; }
    print(name + " as Queue: peek " + first + ", dequeued " + out);
}

function asDeque(string name, Deque<Int> d): void {
    d.addFirst(2);
    d.addFirst(1);
    d.addLast(3);
    Queue<Int> q = d;
    print(name + " as Deque then Queue: " + q.peek() + " size " + q.size() + " " + d.toString());
}

asQueue("ArrayDeque", new ArrayDeque<Int>());
asQueue("LinkedList", new LinkedList<Int>());
asQueue("Stack", new Stack<Int>());
asDeque("ArrayDeque", new ArrayDeque<Int>());
asDeque("LinkedList", new LinkedList<Int>());
asDeque("Stack", new Stack<Int>());

// Expected output:
// ArrayDeque as Queue: peek 1, dequeued 1 2 3
// LinkedList as Queue: peek 1, dequeued 1 2 3
// Stack as Queue: peek 1, dequeued 1 2 3
// ArrayDeque as Deque then Queue: 1 size 3 [1, 2, 3]
// LinkedList as Deque then Queue: 1 size 3 [1, 2, 3]
// Stack as Deque then Queue: 1 size 3 [1, 2, 3]
