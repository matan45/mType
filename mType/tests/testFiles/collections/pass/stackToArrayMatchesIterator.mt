// MYT-571: Stack.toArray() lists the elements in iterator order, top to
// bottom (it used to list them bottom to top). The Deque ends match: the
// front (push, pop, peekFirst) is the top; the rear (addLast, removeLast,
// peekLast, enqueue) is the bottom.
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/primitives/Int.mt";

Stack<Int> s = new Stack<Int>();
s.push(new Int(1));
s.push(new Int(2));
s.push(new Int(3));

string fromIterator = "";
for (Int x : s) {
    fromIterator = fromIterator + x.getValue() + " ";
}
string fromArray = "";
Int[] arr = s.toArray();
for (int i = 0; i < arr.length; i++) {
    fromArray = fromArray + arr[i].getValue() + " ";
}
print("iterator: " + fromIterator);
print("toArray:  " + fromArray);
print("same order: " + (fromIterator == fromArray));

s.addLast(new Int(0));
print("after addLast(0): peekFirst " + s.peekFirst().getValue() + ", peekLast " + s.peekLast().getValue());
s.enqueue(new Int(-1));
print("after enqueue(-1): peekLast " + s.peekLast().getValue() + ", size " + s.size());
print("removeLast: " + s.removeLast().getValue());
print("dequeue (front): " + s.dequeue().getValue());
print("removeFirst: " + s.removeFirst().getValue());
string rest = "";
for (Int x : s.toArray()) {
    rest = rest + x.getValue() + " ";
}
print("rest: " + rest);

// Expected output:
// iterator: 3 2 1
// toArray:  3 2 1
// same order: true
// after addLast(0): peekFirst 3, peekLast 0
// after enqueue(-1): peekLast -1, size 5
// removeLast: -1
// dequeue (front): 3
// removeFirst: 2
// rest: 1 0
