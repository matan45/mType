// MYT-566: drives LinkedList through a List<Int>-typed receiver: the full List,
// Collection and Iterable surface, passing int literals to Int parameters.
// Literals passed to methods inherited from Collection (add, contains, remove)
// are boxed like the others since MYT-614 (item 2).
// Class twin: ifaceListLinkedListClassTwin.mt (identical .expected).
// LinkedList prints an error and returns null for an out-of-range get/removeAt
// where ArrayList throws IndexOutOfBoundsException: pinned as today's library
// behaviour (DECISION, owned by the fail-loud collections story MYT-571).
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";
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

function main(): void {
    List<Int> xs = new LinkedList<Int>();
    print("empty at start: " + xs.isEmpty());
    print("size at start: " + xs.size());
    try {
        xs.first();
        print("first on empty: no throw");
    } catch (NoSuchElementException e) {
        print("first on empty threw: " + e.getMessage());
    }
    try {
        xs.last();
        print("last on empty: no throw");
    } catch (NoSuchElementException e) {
        print("last on empty threw: " + e.getMessage());
    }

    print("add 10: " + xs.add(10));
    xs.add(20);
    xs.add(30);
    xs.add(20);
    print("size: " + xs.size());
    print("empty: " + xs.isEmpty());
    print("get 0: " + xs.get(0).getValue());
    Int second = xs.get(1);
    print("get 1: " + second.getValue());
    print("first: " + xs.first().getValue());
    print("last: " + xs.last().getValue());
    print("contains 30: " + xs.contains(30));
    print("contains 99: " + xs.contains(99));
    print("indexOf 20: " + xs.indexOf(20));
    print("lastIndexOf 20: " + xs.lastIndexOf(20));
    print("indexOf 99: " + xs.indexOf(99));

    xs.set(2, 35);
    print("get 2 after set: " + xs.get(2).getValue());
    print("remove 20: " + xs.remove(20));
    print("remove 99: " + xs.remove(99));
    print("size after remove: " + xs.size());
    print("removeAt 0: " + xs.removeAt(0));
    try {
        xs.removeAt(9);
        print("removeAt 9: no throw");
    } catch (IndexOutOfBoundsException e) {
        print("removeAt 9 threw: " + e.getMessage());
    }
    print("get 0 after removeAt: " + xs.get(0).getValue());

    Int[] more = new Int[3];
    more[0] = new Int(40);
    more[1] = new Int(50);
    more[2] = new Int(60);
    xs.addAll(more);
    print("size after addAll: " + xs.size());
    xs.reverse();
    print("first after reverse: " + xs.first().getValue());
    print("last after reverse: " + xs.last().getValue());
    Int[] arr = xs.toArray();
    print("toArray: " + joinArray(arr));
    print("toArray length: " + arr.length);
    print("iterator: " + joinIterator(xs.iterator()));
    print("hashCode stable: " + (xs.hashCode() == xs.hashCode()));

    try {
        Int bad = xs.get(99);
        print("get 99 returned null: " + (bad == null));
    } catch (IndexOutOfBoundsException e) {
        print("get 99 threw: " + e.getMessage());
    }

    xs.clear();
    print("size after clear: " + xs.size());
    print("empty after clear: " + xs.isEmpty());
    print("contains 60 after clear: " + xs.contains(60));
}
main();

// Expected output:
// empty at start: true
// size at start: 0
// first on empty threw: LinkedList.first: list is empty
// last on empty threw: LinkedList.last: list is empty
// add 10: true
// size: 4
// empty: false
// get 0: 10
// get 1: 20
// first: 10
// last: 20
// contains 30: true
// contains 99: false
// indexOf 20: 1
// lastIndexOf 20: 3
// indexOf 99: -1
// get 2 after set: 35
// remove 20: true
// remove 99: false
// size after remove: 3
// removeAt 0: 10
// removeAt 9 threw: Index 9 out of bounds for size 2
// get 0 after removeAt: 35
// size after addAll: 5
// first after reverse: 60
// last after reverse: 35
// toArray: 60,50,40,20,35
// toArray length: 5
// iterator: 60,50,40,20,35
// hashCode stable: true
// get 99 threw: Index 99 out of bounds for size 5
// size after clear: 0
// empty after clear: true
// contains 60 after clear: false
