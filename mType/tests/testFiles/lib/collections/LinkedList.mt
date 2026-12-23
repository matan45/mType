// LinkedList<T> - Doubly linked list implementation for O(1) insertions and deletions
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::linkedList). Rename here and there together, or the
// stdlibContractNames test in CollectionsTestSuite fails.
//   class: LinkedList   type parameters: T   fields: head, tail, count (JSON)
//   nodes: internal/Node.mt
//
// FAIL-LOUD CONTRACT (MYT-571): a null element throws IllegalArgumentException,
// an index out of range throws IndexOutOfBoundsException, and first/last,
// removeFirst/removeLast, peek/peekFirst/peekLast, pop and dequeue on an empty
// list throw NoSuchElementException. Nothing is printed.
//
// QUEUE (MYT-584): Deque extends Queue, so a LinkedList is also a Queue<T>
// (enqueue at the rear; dequeue, peek and peekOrNull at the front).
//
// BASE (MYT-573): AbstractList provides indexOf, lastIndexOf, equals, hashCode,
// toString and addAll.
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/collections/AbstractList.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/iterators/LinkedListIterator.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/StreamImpl.mt";
import * from "../../lib/internal/Node.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/utils/SortUtils.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";

class LinkedList<T> extends AbstractList<T> implements List<T>, Deque<T> {

    Node<T>? head;
    Node<T>? tail;
    int count;

    constructor() {
        this.head = null;
        this.tail = null;
        this.count = 0;
    }

    @Override
    public function add(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("LinkedList.add: element cannot be null");
        }

        Node<T> newNode = new Node<T>(item);

        if (this.head == null) {
            this.head = newNode;
            this.tail = newNode;
        } else {
            // MYT-608: a non-empty list has a tail, but the check is on head,
            // so the nullable tail is read through a checked local.
            Node<T>? last = this.tail;
            if (last != null) {
                newNode.prev = last;
                last.next = newNode;
            }
            this.tail = newNode;
        }
        this.count++;
        return true;
    }

    public function addFirst(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("LinkedList.addFirst: element cannot be null");
        }

        Node<T> newNode = new Node<T>(item);

        if (this.head == null) {
            this.head = newNode;
            this.tail = newNode;
        } else {
            newNode.next = this.head;
            this.head.prev = newNode;
            this.head = newNode;
        }
        this.count++;
    }

    public function addLast(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("LinkedList.addLast: element cannot be null");
        }
        this.add(item);
    }

    // Inserts at index, shifting later elements right; index == size() appends.
    @Override
    public function add(int index, T item): void {
        if (item == null) {
            throw new IllegalArgumentException("LinkedList.add: element cannot be null");
        }

        if (index < 0 || index > this.count) {
            throw new IndexOutOfBoundsException("Index " + index + " out of bounds for size " + this.count);
        }

        if (index == 0) {
            this.addFirst(item);
            return;
        }

        if (index == this.count) {
            this.addLast(item);
            return;
        }

        Node<T>? current = this.getNodeAt(index);
        if (current != null) {
            Node<T> newNode = new Node<T>(item, current.prev, current);
            if (current.prev != null) {
                current.prev.next = newNode;
            }
            current.prev = newNode;
            this.count++;
        }
    }

    @Override
    public function get(int index): T {
        if (index < 0 || index >= this.count) {
            throw new IndexOutOfBoundsException("Index " + index + " out of bounds for size " + this.count);
        }

        Node<T>? node = this.getNodeAt(index);
        if (node != null) {
            return node.data;
        }
        return null;
    }

    @Override
    public function set(int index, T item): void {
        if (index < 0 || index >= this.count) {
            throw new IndexOutOfBoundsException("Index " + index + " out of bounds for size " + this.count);
        }

        if (item == null) {
            throw new IllegalArgumentException("LinkedList.set: element cannot be null");
        }

        Node<T>? node = this.getNodeAt(index);
        if (node != null) {
            node.data = item;
        }
    }

    // Removes and returns the element at index (MYT-583: was bool).
    @Override
    public function removeAt(int index): T {
        Node<T>? nodeToRemove = this.getNodeAt(index);
        if (nodeToRemove == null) {
            throw new IndexOutOfBoundsException("Index " + index + " out of bounds for size " + this.count);
        }
        T removed = nodeToRemove.data;
        this.removeNode(nodeToRemove);
        return removed;
    }

    @Override
    public function remove(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("LinkedList.remove: element cannot be null");
        }

        Node<T>? current = this.head;
        while (current != null) {
            if (current.data != null && current.data.equals(item)) {
                this.removeNode(current);
                return true;
            }
            current = current.next;
        }
        return false;
    }

    public function removeFirst(): T {
        if (this.head == null) {
            throw new NoSuchElementException("LinkedList.removeFirst: list is empty");
        }

        T data = this.head.data;
        this.removeNode(this.head);
        return data;
    }

    public function removeLast(): T {
        if (this.tail == null) {
            throw new NoSuchElementException("LinkedList.removeLast: list is empty");
        }

        T data = this.tail.data;
        this.removeNode(this.tail);
        return data;
    }

    @Override
    public function contains(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("LinkedList.contains: element cannot be null");
        }

        Node<T>? current = this.head;
        while (current != null) {
            if (current.data != null && current.data.equals(item)) {
                return true;
            }
            current = current.next;
        }
        return false;
    }

    @Override
    public function size(): int {
        return this.count;
    }

    @Override
    public function clear(): void {
        this.head = null;
        this.tail = null;
        this.count = 0;
    }

    @Override
    public function first(): T {
        if (this.head == null) {
            throw new NoSuchElementException("LinkedList.first: list is empty");
        }
        return this.head.data;
    }

    @Override
    public function last(): T {
        if (this.tail == null) {
            throw new NoSuchElementException("LinkedList.last: list is empty");
        }
        return this.tail.data;
    }

    @Override
    public function toArray(): T[] {
        T[] result = new T[this.count];
        Node<T>? current = this.head;
        int index = 0;

        while (current != null) {
            if (index >= this.count) {
                return result;
            }
            result[index] = current.data;
            current = current.next;
            index++;
        }
        return result;
    }

    @Override
    public function reverse(): void {
        if (this.count <= 1) {
            return;
        }

        Node<T>? current = this.head;
        Node<T>? temp = null;

        while (current != null) {
            temp = current.prev;
            current.prev = current.next;
            current.next = temp;
            current = current.prev;
        }

        temp = this.head;
        this.head = this.tail;
        this.tail = temp;
    }

    // Removes every element equal to item and returns how many (MYT-574: was
    // removeAll(T), which now means Collection.removeAll(Iterable)).
    public function removeEvery(T item): int {
        if (item == null) {
            throw new IllegalArgumentException("LinkedList.removeEvery: element cannot be null");
        }

        int removedCount = 0;
        Node<T>? current = this.head;

        while (current != null) {
            Node<T>? next = current.next;
            if (current.data != null && current.data.equals(item)) {
                this.removeNode(current);
                removedCount++;
            }
            current = next;
        }

        return removedCount;
    }

    @Override
    public function iterator(): Iterator<T> {
        return new LinkedListIterator<T>(this.head);
    }

    // For subList in AbstractList (see AbstractList.newEmptyList).
    @Override
    protected function newEmptyList(): List<T> {
        return new LinkedList<T>();
    }

    public function peekFirstOrNull(): T? {
        if (this.head == null) {
            return null;
        }
        return this.head.data;
    }

    public function peekLastOrNull(): T? {
        if (this.tail == null) {
            return null;
        }
        return this.tail.data;
    }

    // Queue<T> (MYT-584: Deque extends Queue): the front, as peekFirst.
    public function peek(): T {
        if (this.head == null) {
            throw new NoSuchElementException("LinkedList.peek: list is empty");
        }
        return this.head.data;
    }

    public function peekOrNull(): T? {
        return this.peekFirstOrNull();
    }

    public function peekFirst(): T {
        if (this.head == null) {
            throw new NoSuchElementException("LinkedList.peekFirst: list is empty");
        }
        return this.head.data;
    }

    public function peekLast(): T {
        if (this.tail == null) {
            throw new NoSuchElementException("LinkedList.peekLast: list is empty");
        }
        return this.tail.data;
    }

    public function push(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("LinkedList.push: element cannot be null");
        }
        this.addFirst(item);
    }

    public function pop(): T {
        if (this.head == null) {
            throw new NoSuchElementException("LinkedList.pop: list is empty");
        }
        return this.removeFirst();
    }

    public function enqueue(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("LinkedList.enqueue: element cannot be null");
        }
        this.addLast(item);
    }

    public function dequeue(): T {
        if (this.head == null) {
            throw new NoSuchElementException("LinkedList.dequeue: list is empty");
        }
        return this.removeFirst();
    }

    private function getNodeAt(int index): Node<T>? {
        if (index < 0 || index >= this.count) {
            return null;
        }

        Node<T>? current;

        if (index < this.count / 2) {
            current = this.head;
            for (int i = 0; i < index; i++) {
                if (current != null) {
                    current = current.next;
                }
            }
        } else {
            current = this.tail;
            for (int i = this.count - 1; i > index; i--) {
                if (current != null) {
                    current = current.prev;
                }
            }
        }

        return current;
    }

    private function removeNode(Node<T>? node): void {
        if (node == null) {
            return;
        }

        if (node.prev != null) {
            node.prev.next = node.next;
        } else {
            this.head = node.next;
        }

        if (node.next != null) {
            node.next.prev = node.prev;
        } else {
            this.tail = node.prev;
        }

        this.count--;
    }
}
