// MYT-566: collections returned as interface types and passed to parameters
// typed as a parent interface: List -> Collection -> Iterable widening, a Map
// passed as Iterable<Int> (Map<K,V> extends Iterable<K>), a class-typed
// variable passed to interface parameters, and an int parameter autoboxed into
// Collection.add. Class twin: ifaceAsParameterAndReturnClassTwin.mt
// (identical .expected).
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

function makeArrayList(): List<Int> {
    List<Int> xs = new ArrayList<Int>();
    xs.add(1);
    xs.add(2);
    xs.add(3);
    return xs;
}

function makeLinkedList(): List<Int> {
    return new LinkedList<Int>();
}

function makeSet(): Set<Int> {
    Set<Int> s = new HashSet<Int>();
    s.add(2);
    s.add(4);
    return s;
}

function makeMap(): Map<Int, Int> {
    Map<Int, Int> m = new HashMap<Int, Int>();
    m.put(1, 100);
    m.put(2, 200);
    return m;
}

function makeQueue(): Queue<Int> {
    Queue<Int> q = new ArrayQueue<Int>();
    q.enqueue(5);
    q.enqueue(6);
    return q;
}

function makeStack(): Deque<Int> {
    Deque<Int> d = new Stack<Int>();
    d.push(7);
    d.push(8);
    return d;
}

function widenList(List<Int> xs): Collection<Int> {
    return xs;
}

function widenCollection(Collection<Int> c): Iterable<Int> {
    return c;
}

function keysOf(Map<Int, Int> m): Iterable<Int> {
    return m;
}

function countOf(Collection<Int> c): int {
    return c.size();
}

function sumOf(Iterable<Int> src): int {
    int s = 0;
    Iterator<Int> it = src.iterator();
    while (it.hasNext()) {
        s = s + it.next().getValue();
    }
    it.close();
    return s;
}

function appendTo(Collection<Int> c, int v): bool {
    return c.add(v);
}

function headOf(List<Int> xs): Int {
    return xs.get(0);
}

function main(): void {
    List<Int> list = makeArrayList();
    print("returned List size: " + list.size());
    print("chained call on returned List: " + makeArrayList().get(2).getValue());
    print("List as Collection param: " + countOf(list));
    print("List as Iterable param: " + sumOf(list));
    print("appendTo(List, 4): " + appendTo(list, 4));
    Iterable<Int> widened = widenCollection(widenList(list));
    print("widened to Collection then Iterable: " + sumOf(widened));
    Collection<Int> asCollection = widenList(list);
    print("returned Collection size: " + asCollection.size());
    print("headOf(List): " + headOf(list).getValue());

    List<Int> linked = makeLinkedList();
    appendTo(linked, 7);
    appendTo(linked, 8);
    print("LinkedList via List: count " + countOf(linked) + " sum " + sumOf(linked));

    ArrayList<Int> direct = new ArrayList<Int>();
    direct.add(5);
    print("class variable as Collection param: " + countOf(direct));
    print("class variable as Iterable param: " + sumOf(direct));

    Set<Int> set = makeSet();
    print("Set via Collection and Iterable: count " + countOf(set) + " sum " + sumOf(set));
    print("appendTo(Set, 4) duplicate: " + appendTo(set, 4));

    Map<Int, Int> map = makeMap();
    print("Map keys as Iterable: " + sumOf(keysOf(map)));
    print("Map passed as Iterable directly: " + sumOf(map));
    print("returned Map get 2: " + map.get(2).getValue());

    Queue<Int> queue = makeQueue();
    print("Queue via Collection and Iterable: count " + countOf(queue) + " sum " + sumOf(queue));

    Deque<Int> stack = makeStack();
    print("appendTo(Stack, 9): " + appendTo(stack, 9));
    print("Stack via Collection and Iterable: count " + countOf(stack) + " sum " + sumOf(stack));
    print("Stack peekFirst after appendTo: " + stack.peekFirst().getValue());
}
main();

// Expected output:
// returned List size: 3
// chained call on returned List: 3
// List as Collection param: 3
// List as Iterable param: 6
// appendTo(List, 4): true
// widened to Collection then Iterable: 10
// returned Collection size: 4
// headOf(List): 1
// LinkedList via List: count 2 sum 15
// class variable as Collection param: 1
// class variable as Iterable param: 5
// Set via Collection and Iterable: count 2 sum 6
// appendTo(Set, 4) duplicate: false
// Map keys as Iterable: 3
// Map passed as Iterable directly: 3
// returned Map get 2: 200
// Queue via Collection and Iterable: count 2 sum 11
// appendTo(Stack, 9): true
// Stack via Collection and Iterable: count 3 sum 24
// Stack peekFirst after appendTo: 9
