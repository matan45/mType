// MYT-566: drives HashSet through Set<Int>-typed receivers: the Collection and
// Iterable surface plus union/intersection/difference/isSubsetOf/isSupersetOf,
// passing int literals to Int parameters (native Int store).
// Literals passed to methods inherited from Collection (add, contains, remove)
// are not boxed today (MYT-614 item 2); the output is the same.
// Class twin: ifaceSetHashSetClassTwin.mt (identical .expected).
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

function countSum(Int[] arr): string {
    int s = 0;
    for (int i = 0; i < arr.length; i = i + 1) {
        s = s + arr[i].getValue();
    }
    return "" + arr.length + "/" + s;
}

function countSumIter(Iterator<Int> it): string {
    int n = 0;
    int s = 0;
    while (it.hasNext()) {
        s = s + it.next().getValue();
        n = n + 1;
    }
    it.close();
    return "" + n + "/" + s;
}

function main(): void {
    Set<Int> s = new HashSet<Int>();
    print("empty at start: " + s.empty());
    print("add 1: " + s.add(1));
    print("add 2: " + s.add(2));
    print("add 3: " + s.add(3));
    print("add 2 again: " + s.add(2));
    print("size: " + s.size());
    print("contains 2: " + s.contains(2));
    print("contains 7: " + s.contains(7));
    print("remove 2: " + s.remove(2));
    print("remove 2 again: " + s.remove(2));
    print("size after remove: " + s.size());
    Int[] extra = new Int[2];
    extra[0] = new Int(4);
    extra[1] = new Int(5);
    s.addAll(extra);
    print("size after addAll: " + s.size());
    print("toArray count/sum: " + countSum(s.toArray()));
    print("iterator count/sum: " + countSumIter(s.iterator()));

    Set<Int> t = new HashSet<Int>();
    t.add(3);
    t.add(4);
    t.add(6);
    Set<Int> u = s.union(t);
    Set<Int> both = s.intersection(t);
    Set<Int> diff = s.difference(t);
    print("union count/sum: " + countSum(u.toArray()));
    print("intersection count/sum: " + countSum(both.toArray()));
    print("difference count/sum: " + countSum(diff.toArray()));
    print("s subset of union: " + s.isSubsetOf(u));
    print("union superset of t: " + u.isSupersetOf(t));
    print("s subset of t: " + s.isSubsetOf(t));
    print("t superset of s: " + t.isSupersetOf(s));
    print("intersection subset of t: " + both.isSubsetOf(t));
    print("union contains 6: " + u.contains(6));
    print("hashCode stable: " + (s.hashCode() == s.hashCode()));

    s.clear();
    print("size after clear: " + s.size());
    print("empty after clear: " + s.empty());
    print("contains 1 after clear: " + s.contains(1));
    print("t untouched: " + t.size());
}
main();

// Expected output:
// empty at start: true
// add 1: true
// add 2: true
// add 3: true
// add 2 again: false
// size: 3
// contains 2: true
// contains 7: false
// remove 2: true
// remove 2 again: false
// size after remove: 2
// size after addAll: 4
// toArray count/sum: 4/13
// iterator count/sum: 4/13
// union count/sum: 5/19
// intersection count/sum: 2/7
// difference count/sum: 2/6
// s subset of union: true
// union superset of t: true
// s subset of t: false
// t superset of s: false
// intersection subset of t: true
// union contains 6: true
// hashCode stable: true
// size after clear: 0
// empty after clear: true
// contains 1 after clear: false
// t untouched: 3
