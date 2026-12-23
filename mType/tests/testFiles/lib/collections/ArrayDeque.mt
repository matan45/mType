// ArrayDeque<T> - a growable ring buffer usable as a stack, a queue or both (MYT-584).
//
// Each end operation has its own body (no shared helper call): through a
// Queue<T> receiver the extra call made ArrayDeque ~40 % slower than
// ArrayQueue (queue_arraydeque_hot.mt, MYT-584).
//
// Layout: `data` is a ring of `capacity` slots. The front element is at `head`
// and the deque holds `count` elements, so the rear is at
// (head + count - 1) % capacity. Every end operation is amortised O(1): when
// the ring is full it doubles and is unrolled so that `head` is 0 again.
//
// As a Deque (and so a Queue) the FRONT is where push, pop, peek, addFirst,
// removeFirst, peekFirst and dequeue work, and the REAR is where addLast,
// removeLast, peekLast, enqueue and add work, as in Java's ArrayDeque.
// Iteration and toArray() both run front to rear.
//
// FAIL-LOUD CONTRACT (as MYT-571): a null element throws
// IllegalArgumentException, and removing or peeking (other than the ...OrNull
// forms) on an empty deque throws NoSuchElementException. Nothing is printed.
//
// BASE (MYT-573): AbstractCollection provides isEmpty, addAll (through add,
// which appends at the rear), forEach, stream, hashCode and toString, in
// iteration order. equals stays identity, as for ArrayQueue and Stack (and
// Java's ArrayDeque).
//
// JSON: not a collection the runtime knows by name, so it serialises as a plain
// object (its fields, ring layout included) and deserialises back to an equal
// deque (collections/pass/arrayDequeJson.mt).
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/collections/AbstractCollection.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/iterators/QueueIterator.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/StreamImpl.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";

class ArrayDeque<T> extends AbstractCollection<T> implements Deque<T> {
    T[] data;
    int capacity;
    int head;
    int count;

    public constructor() {
        this.capacity = 8;
        this.data = new T[this.capacity];
        this.head = 0;
        this.count = 0;
    }

    // ===== Front =====

    public function addFirst(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("ArrayDeque.addFirst: element cannot be null");
        }
        if (this.count >= this.capacity) {
            this.grow();
        }
        this.head = (this.head - 1 + this.capacity) % this.capacity;
        this.data[this.head] = item;
        this.count++;
    }

    public function removeFirst(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("ArrayDeque.removeFirst: deque is empty");
        }
        T item = this.data[this.head];
        this.data[this.head] = null;
        this.head = (this.head + 1) % this.capacity;
        this.count--;
        return item;
    }

    public function peekFirst(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("ArrayDeque.peekFirst: deque is empty");
        }
        return this.data[this.head];
    }

    public function peekFirstOrNull(): T? {
        if (this.count == 0) {
            return null;
        }
        return this.data[this.head];
    }

    // ===== Rear =====

    public function addLast(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("ArrayDeque.addLast: element cannot be null");
        }
        if (this.count >= this.capacity) {
            this.grow();
        }
        this.data[(this.head + this.count) % this.capacity] = item;
        this.count++;
    }

    public function removeLast(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("ArrayDeque.removeLast: deque is empty");
        }
        int last = (this.head + this.count - 1) % this.capacity;
        T item = this.data[last];
        this.data[last] = null;
        this.count--;
        return item;
    }

    public function peekLast(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("ArrayDeque.peekLast: deque is empty");
        }
        return this.data[(this.head + this.count - 1) % this.capacity];
    }

    public function peekLastOrNull(): T? {
        if (this.count == 0) {
            return null;
        }
        return this.data[(this.head + this.count - 1) % this.capacity];
    }

    // ===== Stack (LIFO, at the front) =====

    public function push(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("ArrayDeque.push: element cannot be null");
        }
        if (this.count >= this.capacity) {
            this.grow();
        }
        this.head = (this.head - 1 + this.capacity) % this.capacity;
        this.data[this.head] = item;
        this.count++;
    }

    public function pop(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("ArrayDeque.pop: deque is empty");
        }
        T item = this.data[this.head];
        this.data[this.head] = null;
        this.head = (this.head + 1) % this.capacity;
        this.count--;
        return item;
    }

    // ===== Queue (FIFO: in at the rear, out at the front) =====

    public function enqueue(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("ArrayDeque.enqueue: element cannot be null");
        }
        if (this.count >= this.capacity) {
            this.grow();
        }
        this.data[(this.head + this.count) % this.capacity] = item;
        this.count++;
    }

    public function dequeue(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("ArrayDeque.dequeue: deque is empty");
        }
        T item = this.data[this.head];
        this.data[this.head] = null;
        this.head = (this.head + 1) % this.capacity;
        this.count--;
        return item;
    }

    public function peek(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("ArrayDeque.peek: deque is empty");
        }
        return this.data[this.head];
    }

    public function peekOrNull(): T? {
        return this.peekFirstOrNull();
    }

    // ===== Collection =====

    // Appends at the rear, as Java's ArrayDeque.add does.
    @Override
    public function add(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("ArrayDeque.add: element cannot be null");
        }
        if (this.count >= this.capacity) {
            this.grow();
        }
        this.data[(this.head + this.count) % this.capacity] = item;
        this.count++;
        return true;
    }

    // Removes the first occurrence from the front and closes the gap, keeping
    // the order of the rest.
    @Override
    public function remove(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("ArrayDeque.remove: element cannot be null");
        }
        for (int i = 0; i < this.count; i++) {
            if (this.data[(this.head + i) % this.capacity].equals(item)) {
                for (int j = i; j < this.count - 1; j++) {
                    this.data[(this.head + j) % this.capacity] = this.data[(this.head + j + 1) % this.capacity];
                }
                this.data[(this.head + this.count - 1) % this.capacity] = null;
                this.count--;
                return true;
            }
        }
        return false;
    }

    @Override
    public function contains(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("ArrayDeque.contains: element cannot be null");
        }
        for (int i = 0; i < this.count; i++) {
            if (this.data[(this.head + i) % this.capacity].equals(item)) {
                return true;
            }
        }
        return false;
    }

    @Override
    public function size(): int {
        return this.count;
    }

    // Vacated slots are cleared so the deque does not keep removed elements alive.
    @Override
    public function clear(): void {
        for (int i = 0; i < this.count; i++) {
            this.data[(this.head + i) % this.capacity] = null;
        }
        this.head = 0;
        this.count = 0;
    }

    // Front to rear, the order of iterator().
    @Override
    public function toArray(): T[] {
        T[] result = new T[this.count];
        for (int i = 0; i < this.count; i++) {
            result[i] = this.data[(this.head + i) % this.capacity];
        }
        return result;
    }

    @Override
    public function iterator(): Iterator<T> {
        int rear = 0;
        if (this.capacity > 0) {
            rear = (this.head + this.count) % this.capacity;
        }
        return new QueueIterator<T>(this.data, this.head, rear, this.capacity, this.count);
    }

    // ===== Internals =====

    // Doubles the ring (from any capacity, including 0 after a JSON round
    // trip of an empty deque) and unrolls it so the front is at slot 0.
    private function grow(): void {
        int newCapacity = this.capacity * 2;
        if (newCapacity < 8) {
            newCapacity = 8;
        }
        T[] newData = new T[newCapacity];
        for (int i = 0; i < this.count; i++) {
            newData[i] = this.data[(this.head + i) % this.capacity];
        }
        this.data = newData;
        this.capacity = newCapacity;
        this.head = 0;
    }
}
