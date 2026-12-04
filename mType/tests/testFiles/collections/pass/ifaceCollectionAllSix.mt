// MYT-566: every collection class driven through a parent-interface parameter.
// driveCollection takes Collection<Int> (ArrayList, LinkedList, HashSet,
// ArrayQueue, Stack); driveIterable takes Iterable<Int> (the same five plus
// HashMap, whose Map<K,V> extends Iterable<K> but not Collection - DECISION).
// ArrayQueue.remove and Stack.remove are stubs that return false: pinned as
// today's library behaviour (DECISION, owned by MYT-571/MYT-584).
// Class twin: ifaceCollectionAllSixClassTwin.mt (identical .expected).
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/Queue.mt";
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/Iterable.mt";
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

function driveCollection(string name, Collection<Int> c): void {
    print("== Collection " + name + " ==");
    print("empty at start: " + c.empty());
    print("add 1: " + c.add(1));
    print("add 2: " + c.add(2));
    print("add 2 again: " + c.add(2));
    print("add 3: " + c.add(3));
    print("size: " + c.size());
    print("contains 2: " + c.contains(2));
    print("contains 9: " + c.contains(9));
    print("remove 1: " + c.remove(1));
    print("remove 9: " + c.remove(9));
    print("size after remove: " + c.size());
    Int[] extra = new Int[2];
    extra[0] = new Int(4);
    extra[1] = new Int(5);
    c.addAll(extra);
    print("size after addAll: " + c.size());
    print("toArray count/sum: " + countSum(c.toArray()));
    print("iterator count/sum: " + countSumIter(c.iterator()));
    print("hashCode stable: " + (c.hashCode() == c.hashCode()));
    c.clear();
    print("size after clear: " + c.size());
    print("empty after clear: " + c.empty());
}

function driveIterable(string name, Iterable<Int> src): void {
    print("== Iterable " + name + " ==");
    print("toArray count/sum: " + countSum(src.toArray()));
    print("iterator count/sum: " + countSumIter(src.iterator()));
}

function main(): void {
    driveCollection("ArrayList", new ArrayList<Int>());
    driveCollection("LinkedList", new LinkedList<Int>());
    driveCollection("HashSet", new HashSet<Int>());
    driveCollection("ArrayQueue", new ArrayQueue<Int>());
    driveCollection("Stack", new Stack<Int>());

    List<Int> arrayList = new ArrayList<Int>();
    arrayList.add(1);
    arrayList.add(2);
    arrayList.add(3);
    driveIterable("ArrayList", arrayList);

    List<Int> linkedList = new LinkedList<Int>();
    linkedList.add(1);
    linkedList.add(2);
    linkedList.add(3);
    driveIterable("LinkedList", linkedList);

    Set<Int> hashSet = new HashSet<Int>();
    hashSet.add(1);
    hashSet.add(2);
    hashSet.add(3);
    driveIterable("HashSet", hashSet);

    Queue<Int> queue = new ArrayQueue<Int>();
    queue.enqueue(1);
    queue.enqueue(2);
    queue.enqueue(3);
    driveIterable("ArrayQueue", queue);

    Deque<Int> stack = new Stack<Int>();
    stack.push(1);
    stack.push(2);
    stack.push(3);
    driveIterable("Stack", stack);

    Map<Int, Int> hashMap = new HashMap<Int, Int>();
    hashMap.put(1, 10);
    hashMap.put(2, 20);
    hashMap.put(3, 30);
    driveIterable("HashMap", hashMap);
}
main();

// Expected output:
// == Collection ArrayList ==
// empty at start: true
// add 1: true
// add 2: true
// add 2 again: true
// add 3: true
// size: 4
// contains 2: true
// contains 9: false
// remove 1: true
// remove 9: false
// size after remove: 3
// size after addAll: 5
// toArray count/sum: 5/16
// iterator count/sum: 5/16
// hashCode stable: true
// size after clear: 0
// empty after clear: true
// == Collection LinkedList ==
// empty at start: true
// add 1: true
// add 2: true
// add 2 again: true
// add 3: true
// size: 4
// contains 2: true
// contains 9: false
// remove 1: true
// remove 9: false
// size after remove: 3
// size after addAll: 5
// toArray count/sum: 5/16
// iterator count/sum: 5/16
// hashCode stable: true
// size after clear: 0
// empty after clear: true
// == Collection HashSet ==
// empty at start: true
// add 1: true
// add 2: true
// add 2 again: false
// add 3: true
// size: 3
// contains 2: true
// contains 9: false
// remove 1: true
// remove 9: false
// size after remove: 2
// size after addAll: 4
// toArray count/sum: 4/14
// iterator count/sum: 4/14
// hashCode stable: true
// size after clear: 0
// empty after clear: true
// == Collection ArrayQueue ==
// empty at start: true
// add 1: true
// add 2: true
// add 2 again: true
// add 3: true
// size: 4
// contains 2: true
// contains 9: false
// remove 1: false
// remove 9: false
// size after remove: 4
// size after addAll: 6
// toArray count/sum: 6/17
// iterator count/sum: 6/17
// hashCode stable: true
// size after clear: 0
// empty after clear: true
// == Collection Stack ==
// empty at start: true
// add 1: true
// add 2: true
// add 2 again: true
// add 3: true
// size: 4
// contains 2: true
// contains 9: false
// remove 1: false
// remove 9: false
// size after remove: 4
// size after addAll: 6
// toArray count/sum: 6/17
// iterator count/sum: 6/17
// hashCode stable: true
// size after clear: 0
// empty after clear: true
// == Iterable ArrayList ==
// toArray count/sum: 3/6
// iterator count/sum: 3/6
// == Iterable LinkedList ==
// toArray count/sum: 3/6
// iterator count/sum: 3/6
// == Iterable HashSet ==
// toArray count/sum: 3/6
// iterator count/sum: 3/6
// == Iterable ArrayQueue ==
// toArray count/sum: 3/6
// iterator count/sum: 3/6
// == Iterable Stack ==
// toArray count/sum: 3/6
// iterator count/sum: 3/6
// == Iterable HashMap ==
// toArray count/sum: 3/6
// iterator count/sum: 3/6
