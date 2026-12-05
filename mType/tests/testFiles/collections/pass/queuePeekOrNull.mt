// MYT-574: Queue.peekOrNull() and Deque.peekFirstOrNull() / peekLastOrNull()
// return null on an empty collection, where peek/peekFirst/peekLast throw.
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/Queue.mt";
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/primitives/Int.mt";

function show(Int? v): string {
    if (v == null) {
        return "null";
    }
    return "" + v.getValue();
}

Queue<Int> q = new ArrayQueue<Int>();
print("queue empty: " + show(q.peekOrNull()));
q.enqueue(new Int(1));
q.enqueue(new Int(2));
print("queue: " + show(q.peekOrNull()));

Deque<Int> s = new Stack<Int>();
Deque<Int> l = new LinkedList<Int>();
print("stack empty: " + show(s.peekFirstOrNull()) + " " + show(s.peekLastOrNull()));
print("linked empty: " + show(l.peekFirstOrNull()) + " " + show(l.peekLastOrNull()));
s.push(new Int(1)); s.push(new Int(2));
l.addLast(new Int(1)); l.addLast(new Int(2));
print("stack: " + show(s.peekFirstOrNull()) + " " + show(s.peekLastOrNull()));
print("linked: " + show(l.peekFirstOrNull()) + " " + show(l.peekLastOrNull()));

// Expected output:
// queue empty: null
// queue: 1
// stack empty: null null
// linked empty: null null
// stack: 2 1
// linked: 1 2
