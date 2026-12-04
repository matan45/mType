// MYT-566 CANARY MYT-614 (item 1): for-each over an interface-typed source -
// List, Set, Map, Queue and Deque locals, Collection and Iterable parameters,
// and a call returning List<Int> - does not compile. The first error reported
// (in sumIterable) is "Type error: Cannot use for-each loop on type
// 'Iterable<Int>' - class definition not found"
// (TypeValidator::validateAndExtractIterableElementType looks up classes only).
// The .expected holds the correct output, identical to the class twin
// ifaceIterableForEachClassTwin.mt; this test stays red until fixed.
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
import * from "../../lib/primitives/Int.mt";

function sumIterable(Iterable<Int> src): int {
    int s = 0;
    for (Int v : src) {
        s = s + v.getValue();
    }
    return s;
}

function joinCollection(Collection<Int> src): string {
    string out = "";
    int n = 0;
    for (Int v : src) {
        if (n > 0) { out = out + ","; }
        out = out + v.getValue();
        n = n + 1;
    }
    return out;
}

function makeList(): List<Int> {
    List<Int> xs = new ArrayList<Int>();
    xs.add(7);
    xs.add(8);
    return xs;
}

function main(): void {
    List<Int> arrayList = new ArrayList<Int>();
    arrayList.add(1);
    arrayList.add(2);
    arrayList.add(3);
    string a = "";
    for (Int v : arrayList) { a = a + v.getValue(); }
    print("List over ArrayList: " + a);

    List<Int> linkedList = new LinkedList<Int>();
    linkedList.add(1);
    linkedList.add(2);
    linkedList.add(3);
    string b = "";
    for (Int v : linkedList) { b = b + v.getValue(); }
    print("List over LinkedList: " + b);

    Set<Int> hashSet = new HashSet<Int>();
    hashSet.add(1);
    hashSet.add(2);
    hashSet.add(3);
    int setSum = 0;
    for (Int v : hashSet) { setSum = setSum + v.getValue(); }
    print("Set over HashSet sum: " + setSum);

    Map<Int, Int> hashMap = new HashMap<Int, Int>();
    hashMap.put(1, 10);
    hashMap.put(2, 20);
    hashMap.put(3, 30);
    int keySum = 0;
    for (Int k : hashMap) { keySum = keySum + k.getValue(); }
    print("Map over HashMap key sum: " + keySum);

    Queue<Int> queue = new ArrayQueue<Int>();
    queue.enqueue(1);
    queue.enqueue(2);
    queue.enqueue(3);
    string q = "";
    for (Int v : queue) { q = q + v.getValue(); }
    print("Queue over ArrayQueue: " + q);

    Deque<Int> deque = new LinkedList<Int>();
    deque.addLast(1);
    deque.addLast(2);
    deque.addLast(3);
    string d = "";
    for (Int v : deque) { d = d + v.getValue(); }
    print("Deque over LinkedList: " + d);

    Deque<Int> stack = new Stack<Int>();
    stack.push(1);
    stack.push(2);
    stack.push(3);
    string s = "";
    for (Int v : stack) { s = s + v.getValue(); }
    print("Deque over Stack: " + s);

    print("Collection parameter: " + joinCollection(arrayList));
    print("Iterable parameter, Map keys sum: " + sumIterable(hashMap));
    print("Iterable parameter, Stack sum: " + sumIterable(stack));

    string r = "";
    for (Int v : makeList()) { r = r + v.getValue(); }
    print("returned collection: " + r);
}
main();

// Expected output:
// List over ArrayList: 123
// List over LinkedList: 123
// Set over HashSet sum: 6
// Map over HashMap key sum: 6
// Queue over ArrayQueue: 123
// Deque over LinkedList: 123
// Deque over Stack: 321
// Collection parameter: 1,2,3
// Iterable parameter, Map keys sum: 6
// Iterable parameter, Stack sum: 6
// returned collection: 78
