// MYT-584 AC4: Stack implements the whole Deque (and so Queue) with no stub
// and no UnsupportedOperationException. The front is the top, the rear the
// bottom: every Deque operation does what the interface documents.
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/primitives/Int.mt";

Deque<Int> s = new Stack<Int>();
s.push(2);
s.addFirst(3);
s.addLast(1);
s.enqueue(0);
print("front-to-rear " + s.toString());
print("peekFirst " + s.peekFirst() + " peekLast " + s.peekLast() + " peek " + s.peek());
print("removeLast " + s.removeLast() + " removeFirst " + s.removeFirst() + " dequeue " + s.dequeue());
print("pop " + s.pop() + " empty " + s.isEmpty());
print("OrNull on empty: " + (s.peekFirstOrNull() == null) + " " + (s.peekLastOrNull() == null) + " " + (s.peekOrNull() == null));
s.add(5);
s.add(6);
print("remove 5 " + s.remove(5) + " contains 6 " + s.contains(6) + " size " + s.size());

// Expected output:
// front-to-rear [3, 2, 1, 0]
// peekFirst 3 peekLast 0 peek 3
// removeLast 0 removeFirst 3 dequeue 2
// pop 1 empty true
// OrNull on empty: true true true
// remove 5 true contains 6 true size 1
