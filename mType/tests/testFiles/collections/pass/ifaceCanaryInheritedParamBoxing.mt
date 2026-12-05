// MYT-566, was the canary of MYT-614 (item 2): an int literal passed to an
// interface method inherited from a parent interface was not autoboxed.
// List<Int>.add(3) (add is declared on Collection) stored a raw int, while
// ArrayList<Int>.add(3) and List<Int>.set(i, 3) (declared on List itself)
// stored an Int. Each pair below holds the same contents, so the hashes must
// agree.
// This file sees the boxing only through hashCode(), and since MYT-614 (item 4)
// a raw int and a boxed Int hash alike, so it no longer tells them apart. The
// stored value itself is checked by the callback test "MYT-614 Interface Call
// Arguments Are Boxed" (ifaceArgBoxingBootstrap.mt).
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Queue.mt";
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    List<Int> viaList = new ArrayList<Int>();
    viaList.add(1);
    viaList.add(2);
    viaList.add(3);

    ArrayList<Int> viaClass = new ArrayList<Int>();
    viaClass.add(1);
    viaClass.add(2);
    viaClass.add(3);
    print("List add (Collection method) hashes like ArrayList add: " + (viaList.hashCode() == viaClass.hashCode()));

    List<Int> viaSet = new ArrayList<Int>();
    viaSet.add(new Int(0));
    viaSet.add(new Int(0));
    viaSet.add(new Int(0));
    viaSet.set(0, 1);
    viaSet.set(1, 2);
    viaSet.set(2, 3);
    print("List add (Collection method) hashes like List set (own method): " + (viaList.hashCode() == viaSet.hashCode()));

    Queue<Int> queueAdd = new ArrayQueue<Int>();
    queueAdd.add(1);
    queueAdd.add(2);
    Queue<Int> queueEnqueue = new ArrayQueue<Int>();
    queueEnqueue.enqueue(1);
    queueEnqueue.enqueue(2);
    print("Queue add (Collection method) hashes like enqueue (own method): " + (queueAdd.hashCode() == queueEnqueue.hashCode()));

    Deque<Int> dequeAdd = new LinkedList<Int>();
    dequeAdd.add(1);
    dequeAdd.add(2);
    Deque<Int> dequeAddLast = new LinkedList<Int>();
    dequeAddLast.addLast(1);
    dequeAddLast.addLast(2);
    print("Deque add (Collection method) hashes like addLast (own method): " + (dequeAdd.hashCode() == dequeAddLast.hashCode()));
}
main();

// Expected output:
// List add (Collection method) hashes like ArrayList add: true
// List add (Collection method) hashes like List set (own method): true
// Queue add (Collection method) hashes like enqueue (own method): true
// Deque add (Collection method) hashes like addLast (own method): true
