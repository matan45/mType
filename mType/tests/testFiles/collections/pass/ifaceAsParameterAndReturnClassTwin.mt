// MYT-566 class twin of ifaceAsParameterAndReturn.mt: the same sequence with
// class-typed returns, parameters and locals. Each shared interface helper of
// the interface file becomes one helper per class with the same body; the two
// .expected files must stay identical.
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

function makeArrayList(): ArrayList<Int> {
    ArrayList<Int> xs = new ArrayList<Int>();
    xs.add(1);
    xs.add(2);
    xs.add(3);
    return xs;
}

function makeLinkedList(): LinkedList<Int> {
    return new LinkedList<Int>();
}

function makeSet(): HashSet<Int> {
    HashSet<Int> s = new HashSet<Int>();
    s.add(2);
    s.add(4);
    return s;
}

function makeMap(): HashMap<Int, Int> {
    HashMap<Int, Int> m = new HashMap<Int, Int>();
    m.put(1, 100);
    m.put(2, 200);
    return m;
}

function makeQueue(): ArrayQueue<Int> {
    ArrayQueue<Int> q = new ArrayQueue<Int>();
    q.enqueue(5);
    q.enqueue(6);
    return q;
}

function makeStack(): Stack<Int> {
    Stack<Int> d = new Stack<Int>();
    d.push(7);
    d.push(8);
    return d;
}

function widenListArrayList(ArrayList<Int> xs): ArrayList<Int> {
    return xs;
}

function widenCollectionArrayList(ArrayList<Int> c): ArrayList<Int> {
    return c;
}

function keysOfHashMap(HashMap<Int, Int> m): HashMap<Int, Int> {
    return m;
}

function countOfArrayList(ArrayList<Int> c): int {
    return c.size();
}

function countOfLinkedList(LinkedList<Int> c): int {
    return c.size();
}

function countOfHashSet(HashSet<Int> c): int {
    return c.size();
}

function countOfArrayQueue(ArrayQueue<Int> c): int {
    return c.size();
}

function countOfStack(Stack<Int> c): int {
    return c.size();
}

function sumOfArrayList(ArrayList<Int> src): int {
    int s = 0;
    Iterator<Int> it = src.iterator();
    while (it.hasNext()) {
        s = s + it.next().getValue();
    }
    it.close();
    return s;
}

function sumOfLinkedList(LinkedList<Int> src): int {
    int s = 0;
    Iterator<Int> it = src.iterator();
    while (it.hasNext()) {
        s = s + it.next().getValue();
    }
    it.close();
    return s;
}

function sumOfHashSet(HashSet<Int> src): int {
    int s = 0;
    Iterator<Int> it = src.iterator();
    while (it.hasNext()) {
        s = s + it.next().getValue();
    }
    it.close();
    return s;
}

function sumOfArrayQueue(ArrayQueue<Int> src): int {
    int s = 0;
    Iterator<Int> it = src.iterator();
    while (it.hasNext()) {
        s = s + it.next().getValue();
    }
    it.close();
    return s;
}

function sumOfStack(Stack<Int> src): int {
    int s = 0;
    Iterator<Int> it = src.iterator();
    while (it.hasNext()) {
        s = s + it.next().getValue();
    }
    it.close();
    return s;
}

function sumOfHashMap(HashMap<Int, Int> src): int {
    int s = 0;
    Iterator<Int> it = src.iterator();
    while (it.hasNext()) {
        s = s + it.next().getValue();
    }
    it.close();
    return s;
}

function appendToArrayList(ArrayList<Int> c, int v): bool {
    return c.add(v);
}

function appendToLinkedList(LinkedList<Int> c, int v): bool {
    return c.add(v);
}

function appendToHashSet(HashSet<Int> c, int v): bool {
    return c.add(v);
}

function appendToStack(Stack<Int> c, int v): bool {
    return c.add(v);
}

function headOfArrayList(ArrayList<Int> xs): Int {
    return xs.get(0);
}

function main(): void {
    ArrayList<Int> list = makeArrayList();
    print("returned List size: " + list.size());
    print("chained call on returned List: " + makeArrayList().get(2).getValue());
    print("List as Collection param: " + countOfArrayList(list));
    print("List as Iterable param: " + sumOfArrayList(list));
    print("appendTo(List, 4): " + appendToArrayList(list, 4));
    ArrayList<Int> widened = widenCollectionArrayList(widenListArrayList(list));
    print("widened to Collection then Iterable: " + sumOfArrayList(widened));
    ArrayList<Int> asCollection = widenListArrayList(list);
    print("returned Collection size: " + asCollection.size());
    print("headOf(List): " + headOfArrayList(list).getValue());

    LinkedList<Int> linked = makeLinkedList();
    appendToLinkedList(linked, 7);
    appendToLinkedList(linked, 8);
    print("LinkedList via List: count " + countOfLinkedList(linked) + " sum " + sumOfLinkedList(linked));

    ArrayList<Int> direct = new ArrayList<Int>();
    direct.add(5);
    print("class variable as Collection param: " + countOfArrayList(direct));
    print("class variable as Iterable param: " + sumOfArrayList(direct));

    HashSet<Int> set = makeSet();
    print("Set via Collection and Iterable: count " + countOfHashSet(set) + " sum " + sumOfHashSet(set));
    print("appendTo(Set, 4) duplicate: " + appendToHashSet(set, 4));

    HashMap<Int, Int> map = makeMap();
    print("Map keys as Iterable: " + sumOfHashMap(keysOfHashMap(map)));
    print("Map passed as Iterable directly: " + sumOfHashMap(map));
    print("returned Map get 2: " + map.get(2).getValue());

    ArrayQueue<Int> queue = makeQueue();
    print("Queue via Collection and Iterable: count " + countOfArrayQueue(queue) + " sum " + sumOfArrayQueue(queue));

    Stack<Int> stack = makeStack();
    print("appendTo(Stack, 9): " + appendToStack(stack, 9));
    print("Stack via Collection and Iterable: count " + countOfStack(stack) + " sum " + sumOfStack(stack));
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
