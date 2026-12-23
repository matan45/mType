// ArrayQueue<T> - FIFO operations
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::arrayQueue). Rename here and there together, or the
// stdlibContractNames test in CollectionsTestSuite fails.
//   class: ArrayQueue   type parameters: T
//   fields: data, capacity, front, rear, count (JSON)
//
// FAIL-LOUD CONTRACT (MYT-571): a null element throws IllegalArgumentException,
// and dequeue()/peek() on an empty queue throw NoSuchElementException.
//
// BASE (MYT-573): AbstractCollection provides addAll (through add, which
// enqueues), hashCode and toString, both in FIFO order.
import * from "../../lib/interfaces/Queue.mt";
import * from "../../lib/collections/AbstractCollection.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/iterators/QueueIterator.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/StreamImpl.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";

class ArrayQueue<T> extends AbstractCollection<T> implements Queue<T> {
    T[] data;
    int capacity;
    int front;
    int rear;
    int count;

    constructor() {
        this.capacity = 4;
        this.data = new T[this.capacity];
        this.front = 0;
        this.rear = 0;
        this.count = 0;
    }

    public function enqueue(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("ArrayQueue.enqueue: element cannot be null");
        }
        if (this.count >= this.capacity) {
            this.resize();
        }
        this.data[this.rear] = item;
        this.rear = (this.rear + 1) % this.capacity;
        this.count++;
    }

    public function dequeue(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("ArrayQueue.dequeue: queue is empty");
        }
        T item = this.data[this.front];
        this.data[this.front] = null;
        this.front = (this.front + 1) % this.capacity;
        this.count--;
        return item;
    }

    public function peek(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("ArrayQueue.peek: queue is empty");
        }
        return this.data[this.front];
    }

    public function peekOrNull(): T? {
        if (this.count == 0) {
            return null;
        }
        return this.data[this.front];
    }

    @Override
    public function size(): int {
        return this.count;
    }

    // Vacated slots are cleared so the queue does not keep removed elements alive.
    @Override
    public function clear(): void {
        for (int i = 0; i < this.count; i++) {
            this.data[(this.front + i) % this.capacity] = null;
        }
        this.front = 0;
        this.rear = 0;
        this.count = 0;
    }

    @Override
    public function contains(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("ArrayQueue.contains: element cannot be null");
        }
        for (int i = 0; i < this.count; i++) {
            int index = (this.front + i) % this.capacity;
            if (this.data[index].equals(item)) {
                return true;
            }
        }
        return false;
    }

    @Override
    public function toArray(): T[] {
        T[] result = new T[this.count];
        for (int i = 0; i < this.count; i++) {
            int index = (this.front + i) % this.capacity;
            result[i] = this.data[index];
        }
        return result;
    }

    @Override
    public function iterator(): Iterator<T> {
        return new QueueIterator<T>(this.data, this.front, this.rear, this.capacity, this.count);
    }

    @Override
    public function add(T item): bool {
        this.enqueue(item);
        return true;
    }

    // Removes the first occurrence from the front and closes the gap, keeping
    // FIFO order (MYT-571; it used to return false always).
    @Override
    public function remove(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("ArrayQueue.remove: element cannot be null");
        }
        for (int i = 0; i < this.count; i++) {
            if (this.data[(this.front + i) % this.capacity].equals(item)) {
                for (int j = i; j < this.count - 1; j++) {
                    this.data[(this.front + j) % this.capacity] = this.data[(this.front + j + 1) % this.capacity];
                }
                this.data[(this.front + this.count - 1) % this.capacity] = null;
                this.rear = (this.rear - 1 + this.capacity) % this.capacity;
                this.count--;
                return true;
            }
        }
        return false;
    }

    // Grows from any capacity, including 0: a queue deserialised from an
    // empty JSON array has capacity 0 (MYT-571).
    function resize(): void {
        int oldCapacity = this.capacity;
        int newCapacity = this.capacity * 2;
        if (newCapacity < 4) {
            newCapacity = 4;
        }
        this.capacity = newCapacity;
        T[] newData = new T[this.capacity];

        for (int i = 0; i < this.count; i++) {
            newData[i] = this.data[(this.front + i) % oldCapacity];
        }

        this.data = newData;
        this.front = 0;
        this.rear = this.count;
    }
}
