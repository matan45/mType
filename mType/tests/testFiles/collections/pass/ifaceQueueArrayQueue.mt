// MYT-566: drives ArrayQueue through a Queue<Int>-typed receiver: the Queue,
// Collection and Iterable surface, including wrap-around and resize, passing
// int literals to Int parameters (boxed at the call site, also for the
// Collection-inherited add, contains and remove since MYT-614 item 2).
// ArrayQueue.remove is a stub that
// returns false: pinned as today's library behaviour (DECISION, MYT-571/MYT-584).
// Class twin: ifaceQueueArrayQueueClassTwin.mt (identical .expected).
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/interfaces/Queue.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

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

function main(): void {
    Queue<Int> q = new ArrayQueue<Int>();
    print("empty at start: " + q.empty());
    print("size at start: " + q.size());
    Int p0 = q.peek();
    print("peek on empty is null: " + (p0 == null));
    Int d0 = q.dequeue();
    print("dequeue on empty is null: " + (d0 == null));

    q.enqueue(1);
    q.enqueue(2);
    q.enqueue(3);
    print("add 4: " + q.add(4));
    print("size: " + q.size());
    print("peek: " + q.peek().getValue());
    print("dequeue: " + q.dequeue().getValue());
    // capacity 4: 5 wraps around to slot 0, 6 forces a resize to 8
    q.enqueue(5);
    q.enqueue(6);
    print("size after wrap and resize: " + q.size());
    print("contains 5: " + q.contains(5));
    print("contains 1: " + q.contains(1));
    // STUB: ArrayQueue.remove always returns false (MYT-571/MYT-584)
    print("remove 3 (stub): " + q.remove(3));
    print("size after remove: " + q.size());

    Int[] extra = new Int[2];
    extra[0] = new Int(7);
    extra[1] = new Int(8);
    q.addAll(extra);
    print("size after addAll: " + q.size());
    print("toArray: " + joinArray(q.toArray()));
    print("iterator: " + joinIterator(q.iterator()));
    print("hashCode stable: " + (q.hashCode() == q.hashCode()));

    string drained = "";
    while (!q.empty()) {
        if (drained != "") { drained = drained + ","; }
        drained = drained + q.dequeue().getValue();
    }
    print("drain order: " + drained);
    print("size after drain: " + q.size());

    q.enqueue(9);
    q.clear();
    print("size after clear: " + q.size());
    Int p1 = q.peek();
    print("peek after clear is null: " + (p1 == null));
}
main();

// Expected output:
// empty at start: true
// size at start: 0
// peek on empty is null: true
// dequeue on empty is null: true
// add 4: true
// size: 4
// peek: 1
// dequeue: 1
// size after wrap and resize: 5
// contains 5: true
// contains 1: false
// remove 3 (stub): false
// size after remove: 5
// size after addAll: 7
// toArray: 2,3,4,5,6,7,8
// iterator: 2,3,4,5,6,7,8
// hashCode stable: true
// drain order: 2,3,4,5,6,7,8
// size after drain: 0
// size after clear: 0
// peek after clear is null: true
