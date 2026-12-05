// MYT-571: ArrayQueue.remove(T) removes the first occurrence from the front
// and keeps FIFO order, also after the ring buffer has wrapped around. It
// used to be a stub that always returned false.
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/primitives/Int.mt";

function show(ArrayQueue<Int> q): void {
    string line = "";
    for (Int x : q) {
        line = line + x.getValue() + " ";
    }
    print("[" + line + "] size " + q.size());
}

ArrayQueue<Int> q = new ArrayQueue<Int>();
q.enqueue(new Int(1));
q.enqueue(new Int(2));
q.enqueue(new Int(3));
q.dequeue();
q.enqueue(new Int(4));
q.enqueue(new Int(2));
show(q);

print("remove 2: " + q.remove(new Int(2)));
show(q);
print("remove 7: " + q.remove(new Int(7)));
print("remove 2: " + q.remove(new Int(2)));
q.enqueue(new Int(5));
show(q);
print("dequeue: " + q.dequeue().getValue());
print("peek: " + q.peek().getValue());
print("contains 3: " + q.contains(new Int(3)));

// Expected output:
// [2 3 4 2 ] size 4
// remove 2: true
// [3 4 2 ] size 3
// remove 7: false
// remove 2: true
// [3 4 5 ] size 3
// dequeue: 3
// peek: 4
// contains 3: false
