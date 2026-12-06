// MYT-566: drives Stack through a Deque<Int>-typed receiver with the same body
// as ifaceDequeLinkedList.mt. Since MYT-571 Stack has no stub methods: the
// front of the deque is the top, the rear the bottom; addLast, removeLast,
// enqueue (adds to the rear) and remove(T) are implemented, toArray() and
// iterator() both run top to bottom, and empty-deque reads throw
// NoSuchElementException. Stack.add still pushes (front), where LinkedList.add
// appends (rear), so the output differs from LinkedList's.
// Class twin: ifaceDequeStackClassTwin.mt (identical .expected).
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";

function joinArray(Int[] arr): string {
    string out = "";
    for (int i = 0; i < arr.length; i = i + 1) {
        if (i > 0) { out = out + ","; }
        out = out + arr[i].getValue();
    }
    return out;
}

function joinIterator(Iterator<Int> it): string {
    string out = "";
    int n = 0;
    while (it.hasNext()) {
        Int v = it.next();
        if (n > 0) { out = out + ","; }
        out = out + v.getValue();
        n = n + 1;
    }
    it.close();
    return out;
}

function show(Int? v): string {
    if (v != null) {
        return "" + v.getValue();
    }
    return "null";
}

function main(): void {
    Deque<Int> d = new Stack<Int>();
    print("empty at start: " + d.isEmpty());
    try {
        d.peekFirst();
        print("peekFirst on empty: no throw");
    } catch (NoSuchElementException e) {
        print("peekFirst on empty threw: " + e.getMessage());
    }
    try {
        d.peekLast();
        print("peekLast on empty: no throw");
    } catch (NoSuchElementException e) {
        print("peekLast on empty threw: " + e.getMessage());
    }
    try {
        d.removeFirst();
        print("removeFirst on empty: no throw");
    } catch (NoSuchElementException e) {
        print("removeFirst on empty threw: " + e.getMessage());
    }
    try {
        d.removeLast();
        print("removeLast on empty: no throw");
    } catch (NoSuchElementException e) {
        print("removeLast on empty threw: " + e.getMessage());
    }

    d.addLast(2);
    d.addFirst(1);
    d.addLast(3);
    d.push(0);
    d.enqueue(4);
    print("add 5: " + d.add(5));
    print("size: " + d.size());
    print("toArray: " + joinArray(d.toArray()));
    print("peekFirst: " + show(d.peekFirst()));
    print("peekLast: " + show(d.peekLast()));
    print("pop: " + show(d.pop()));
    print("dequeue: " + show(d.dequeue()));
    print("removeLast: " + show(d.removeLast()));
    print("removeFirst: " + show(d.removeFirst()));
    print("size after removals: " + d.size());
    print("contains 3: " + d.contains(3));
    print("contains 9: " + d.contains(9));

    Int[] more = new Int[2];
    more[0] = new Int(6);
    more[1] = new Int(7);
    d.addAll(more);
    print("toArray after addAll: " + joinArray(d.toArray()));
    print("remove 6: " + d.remove(6));
    print("remove 9: " + d.remove(9));
    print("toArray after remove: " + joinArray(d.toArray()));
    print("iterator: " + joinIterator(d.iterator()));
    print("hashCode stable: " + (d.hashCode() == d.hashCode()));

    d.clear();
    print("size after clear: " + d.size());
    print("empty after clear: " + d.isEmpty());
}
main();

// Expected output:
// empty at start: true
// peekFirst on empty threw: Stack.peekFirst: stack is empty
// peekLast on empty threw: Stack.peekLast: stack is empty
// removeFirst on empty threw: Stack.removeFirst: stack is empty
// removeLast on empty threw: Stack.removeLast: stack is empty
// add 5: true
// size: 6
// toArray: 5,0,1,2,3,4
// peekFirst: 5
// peekLast: 4
// pop: 5
// dequeue: 0
// removeLast: 4
// removeFirst: 1
// size after removals: 2
// contains 3: true
// contains 9: false
// toArray after addAll: 7,6,2,3
// remove 6: true
// remove 9: false
// toArray after remove: 7,2,3
// iterator: 7,2,3
// hashCode stable: true
// size after clear: 0
// empty after clear: true
