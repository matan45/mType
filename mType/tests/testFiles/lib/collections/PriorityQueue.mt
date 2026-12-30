// PriorityQueue<T> - a binary min-heap ordered by a comparator (MYT-586).
//
// The element the comparator orders first is always at the front: dequeue()
// and peek() return the smallest element, so a reversed comparator gives a
// max-heap. Elements that compare equal all come out (in no particular order
// among themselves).
//
// Layout: `heap[0 .. count)` is an implicit binary tree in an array (the
// children of slot i are 2i+1 and 2i+2) with heap[parent] <= heap[child].
// enqueue and dequeue are O(log n) (sift up / sift down, iterative), peek is
// O(1), contains and remove(item) are O(n).
//
// ITERATION ORDER IS UNSPECIFIED: iterator() and toArray() return the heap
// array order, not sorted order. Dequeue repeatedly for sorted output.
//
// Construction: new PriorityQueue<T>(comparator), or PriorityQueue::natural<U>()
// for elements that implement Comparable (Int, Float, String, Bool and user
// classes). A class type parameter cannot be bounded for one constructor only,
// so natural order is a static factory with its own bounded type parameter.
//
// FAIL-LOUD CONTRACT (as MYT-571): a null element or comparator throws
// IllegalArgumentException; dequeue() and peek() on an empty queue throw
// NoSuchElementException; peekOrNull() returns null.
//
// BASE (MYT-573): AbstractCollection provides isEmpty, addAll (through add,
// which enqueues), forEach, stream, hashCode and toString, in heap order.
//
// JSON: not serialisable. Its comparator is a function value, which JSON
// cannot represent, so Json.serialize throws UnsupportedOperationException
// naming the field (collections/error/priorityQueueJsonUnsupported.mt). To
// persist one, serialise toArray() and rebuild with addAll.
import * from "../../lib/interfaces/Queue.mt";
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/collections/AbstractCollection.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/iterators/ArrayIteratorHelper.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/StreamImpl.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";
import * from "../../lib/exceptions/UnsupportedOperationException.mt";

class PriorityQueue<T> extends AbstractCollection<T> implements Queue<T> {
    T[] heap;
    int count;
    Comparator<T> comparator;

    public constructor(Comparator<T> comparator) {
        if (comparator == null) {
            throw new IllegalArgumentException("PriorityQueue: comparator cannot be null");
        }
        this.comparator = comparator;
        this.heap = new T[16];
        this.count = 0;
    }

    // A queue in natural order (U implements Comparable<U>).
    public static function <U extends Comparable<U>> natural(): PriorityQueue<U> {
        return new PriorityQueue<U>(Comparators::naturalOrder<U>());
    }

    // ===== Queue =====

    public function enqueue(T item): void {
        if (item == null) {
            throw new IllegalArgumentException("PriorityQueue.enqueue: element cannot be null");
        }
        if (this.count >= this.heap.length) {
            this.grow();
        }
        this.heap[this.count] = item;
        this.siftUp(this.count);
        this.count = this.count + 1;
    }

    // Removes and returns the smallest element.
    public function dequeue(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("PriorityQueue.dequeue: queue is empty");
        }
        return this.removeAtSlot(0);
    }

    public function peek(): T {
        if (this.count == 0) {
            throw new NoSuchElementException("PriorityQueue.peek: queue is empty");
        }
        return this.heap[0];
    }

    public function peekOrNull(): T? {
        if (this.count == 0) {
            return null;
        }
        return this.heap[0];
    }

    // ===== Collection =====

    @Override
    public function add(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("PriorityQueue.add: element cannot be null");
        }
        this.enqueue(item);
        return true;
    }

    // Removes one element equal to item (equals, not the comparator).
    @Override
    public function remove(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("PriorityQueue.remove: element cannot be null");
        }
        for (int i = 0; i < this.count; i++) {
            if (this.heap[i].equals(item)) {
                this.removeAtSlot(i);
                return true;
            }
        }
        return false;
    }

    @Override
    public function contains(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("PriorityQueue.contains: element cannot be null");
        }
        for (int i = 0; i < this.count; i++) {
            if (this.heap[i].equals(item)) {
                return true;
            }
        }
        return false;
    }

    @Override
    public function size(): int {
        return this.count;
    }

    @Override
    public function clear(): void {
        for (int i = 0; i < this.count; i++) {
            this.heap[i] = null;
        }
        this.count = 0;
    }

    // Heap order (unspecified), not sorted order.
    @Override
    public function toArray(): T[] {
        T[] result = new T[this.count];
        for (int i = 0; i < this.count; i++) {
            result[i] = this.heap[i];
        }
        return result;
    }

    // Over a snapshot, in heap order (unspecified).
    @Override
    public function iterator(): Iterator<T> {
        return new ArrayIteratorHelper<T>(this.toArray());
    }

    // ===== Heap internals =====

    // Takes the element at slot out, moves the last element into the hole and
    // restores the heap from there (down, or up when it is smaller than its
    // new parent).
    private function removeAtSlot(int slot): T {
        T removed = this.heap[slot];
        int last = this.count - 1;
        T moved = this.heap[last];
        this.heap[last] = null;
        this.count = last;
        if (slot < last) {
            this.heap[slot] = moved;
            this.siftDown(slot);
            if (this.heap[slot] == moved) {
                this.siftUp(slot);
            }
        }
        return removed;
    }

    private function siftUp(int start): void {
        int child = start;
        T item = this.heap[child];
        while (child > 0) {
            int parent = (child - 1) / 2;
            T above = this.heap[parent];
            if (this.comparator.compare(item, above) >= 0) {
                break;
            }
            this.heap[child] = above;
            child = parent;
        }
        this.heap[child] = item;
    }

    private function siftDown(int start): void {
        int parent = start;
        T item = this.heap[parent];
        int half = this.count / 2;
        while (parent < half) {
            int child = 2 * parent + 1;
            int right = child + 1;
            if (right < this.count && this.comparator.compare(this.heap[right], this.heap[child]) < 0) {
                child = right;
            }
            if (this.comparator.compare(item, this.heap[child]) <= 0) {
                break;
            }
            this.heap[parent] = this.heap[child];
            parent = child;
        }
        this.heap[parent] = item;
    }

    private function grow(): void {
        int newLength = this.heap.length * 2;
        if (newLength < 16) {
            newLength = 16;
        }
        T[] bigger = new T[newLength];
        for (int i = 0; i < this.count; i++) {
            bigger[i] = this.heap[i];
        }
        this.heap = bigger;
    }
}
