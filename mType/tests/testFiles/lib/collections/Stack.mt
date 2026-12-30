// Stack<T> - LIFO operations
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::stack). Rename here and there together, or the
// stdlibContractNames test in CollectionsTestSuite fails.
//   class: Stack   type parameters: T   fields: data, capacity, top (JSON)
//
// Layout: data[0] is the bottom, data[top] the top. As a Deque the FRONT is the
// top (push, pop, peek, addFirst, removeFirst, peekFirst, dequeue) and the REAR
// is the bottom (addLast, removeLast, peekLast, enqueue). Iteration and
// toArray() both run front to rear, i.e. top to bottom (MYT-571).
//
// FAIL-LOUD CONTRACT (MYT-571): a null element throws IllegalArgumentException,
// and pop/peek/dequeue/removeFirst/removeLast/peekFirst/peekLast on an empty
// stack throw NoSuchElementException. Nothing is printed.
//
// BASE (MYT-573): AbstractCollection provides addAll (through add, which pushes),
// hashCode and toString, both in iteration order (top to bottom).
//
// DEQUE (MYT-584): Stack keeps implementing the whole Deque (and so Queue),
// with no stub: the bottom-end operations (addLast, removeLast, enqueue) are
// O(n) because the bottom is data[0]. ArrayDeque is the O(1)-at-both-ends
// choice.
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/collections/AbstractCollection.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/iterators/StackIterator.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/StreamImpl.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";

class Stack<T> extends AbstractCollection<T> implements Deque<T> {
    T[] data;
    int capacity;
    int top;

    constructor() {
        this.capacity = 4;
        this.data = new T[this.capacity];
        this.top = -1;
    }

    public function push(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("Stack.push: element cannot be null");
        }
        if (this.top + 1 >= this.capacity) {
            this.resize();
        }
        this.top++;
        this.data[this.top] = item;
    }

    public function pop(): T {
        if (this.top < 0) {
            throw new NoSuchElementException("Stack.pop: stack is empty");
        }
        return this.takeTop();
    }

    public function peek(): T {
        if (this.top < 0) {
            throw new NoSuchElementException("Stack.peek: stack is empty");
        }
        return this.data[this.top];
    }

    @Override
    public function size(): int {
        return this.top + 1;
    }

    // Vacated slots are cleared so the stack does not keep removed elements alive.
    @Override
    public function clear(): void {
        for (int i = 0; i <= this.top; i++) {
            this.data[i] = null;
        }
        this.top = -1;
    }

    @Override
    public function contains(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("Stack.contains: element cannot be null");
        }
        for (int i = 0; i <= this.top; i++) {
            if (this.data[i].equals(item)) {
                return true;
            }
        }
        return false;
    }

    // Top to bottom, the order of iterator() (MYT-571; it used to be bottom to top).
    @Override
    public function toArray(): T[] {
        T[] result = new T[this.top + 1];
        for (int i = 0; i <= this.top; i++) {
            result[i] = this.data[this.top - i];
        }
        return result;
    }

    @Override
    public function iterator(): Iterator<T> {
        return new StackIterator<T>(this.data, this.top);
    }

    @Override
    public function add(T item): bool {
        this.push(item);
        return true;
    }

    // Removes the first occurrence in iteration order (from the top) and
    // returns whether one was found (MYT-571; it used to return false always).
    @Override
    public function remove(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("Stack.remove: element cannot be null");
        }
        for (int i = this.top; i >= 0; i = i - 1) {
            if (this.data[i].equals(item)) {
                for (int j = i; j < this.top; j++) {
                    this.data[j] = this.data[j + 1];
                }
                this.data[this.top] = null;
                this.top--;
                return true;
            }
        }
        return false;
    }

    public function addFirst(T item): void {
        this.push(item);
    }

    public function removeFirst(): T {
        if (this.top < 0) {
            throw new NoSuchElementException("Stack.removeFirst: stack is empty");
        }
        return this.takeTop();
    }

    // Queue<T> (MYT-584: Deque extends Queue): the front, i.e. the top.
    public function peekOrNull(): T? {
        return this.peekFirstOrNull();
    }

    public function peekFirstOrNull(): T? {
        if (this.top < 0) {
            return null;
        }
        return this.data[this.top];
    }

    public function peekLastOrNull(): T? {
        if (this.top < 0) {
            return null;
        }
        return this.data[0];
    }

    public function peekFirst(): T {
        if (this.top < 0) {
            throw new NoSuchElementException("Stack.peekFirst: stack is empty");
        }
        return this.data[this.top];
    }

    // Inserts at the bottom, the rear of the deque. O(n): every element moves
    // up one slot (MYT-571; it used to do nothing).
    public function addLast(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("Stack.addLast: element cannot be null");
        }
        if (this.top + 1 >= this.capacity) {
            this.resize();
        }
        for (int i = this.top; i >= 0; i = i - 1) {
            this.data[i + 1] = this.data[i];
        }
        this.data[0] = item;
        this.top++;
    }

    // Removes the bottom element, the rear of the deque. O(n) (MYT-571; it
    // used to return null).
    public function removeLast(): T {
        if (this.top < 0) {
            throw new NoSuchElementException("Stack.removeLast: stack is empty");
        }
        T item = this.data[0];
        for (int i = 0; i < this.top; i++) {
            this.data[i] = this.data[i + 1];
        }
        this.data[this.top] = null;
        this.top--;
        return item;
    }

    public function peekLast(): T {
        if (this.top < 0) {
            throw new NoSuchElementException("Stack.peekLast: stack is empty");
        }
        return this.data[0];
    }

    // Adds to the rear (the bottom), as Deque documents (MYT-571; it used to
    // push on top). Together with dequeue() a Stack is then FIFO.
    public function enqueue(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("Stack.enqueue: element cannot be null");
        }
        this.addLast(item);
    }

    public function dequeue(): T {
        if (this.top < 0) {
            throw new NoSuchElementException("Stack.dequeue: stack is empty");
        }
        return this.takeTop();
    }

    private function takeTop(): T {
        T item = this.data[this.top];
        this.data[this.top] = null;
        this.top--;
        return item;
    }

    // Grows from any capacity, including 0: a stack deserialised from an
    // empty JSON array has capacity 0 (MYT-571).
    function resize(): void {
        int newCapacity = this.capacity * 2;
        if (newCapacity < 4) {
            newCapacity = 4;
        }
        this.capacity = newCapacity;
        T[] newData = new T[this.capacity];
        for (int i = 0; i <= this.top; i++) {
            newData[i] = this.data[i];
        }
        this.data = newData;
    }
}
