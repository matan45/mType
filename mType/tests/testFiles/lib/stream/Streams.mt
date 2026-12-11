import * from "../Iterator.mt";
import * from "../Iterable.mt";
import * from "Stream.mt";
import * from "StreamImpl.mt";
import * from "../primitives/Int.mt";
import * from "../exceptions/IllegalArgumentException.mt";
import * from "../exceptions/NoSuchElementException.mt";
import * from "../functional/Function.mt";
import * from "../functional/Supplier.mt";
/**
 * Utility class for creating Stream instances from various sources.
 * Provides factory methods similar to Java's Stream class.
 *
 * Example:
 *   Stream<Int> stream = Streams::of<Int>([new Int(1), new Int(2), new Int(3)]);
 *   Stream<String> empty = Streams::empty<String>();
 *   Stream<Int> range = Streams::range(0, 10);
 */
class Streams {
    /**
     * Returns a sequential ordered stream whose elements are the specified values.
     *
     * @param elements the elements of the new stream
     * @return the new stream
     */
    public static function <T> of(T[] elements): Stream<T> {
        if (elements == null) {
            throw new IllegalArgumentException("Streams.of: elements cannot be null");
        }
        Iterator<T> iterator = new ArrayStreamIterator<T>(elements);
        return new StreamImpl<T>(iterator);
    }

    /**
     * Returns an empty sequential stream.
     *
     * @return an empty sequential stream
     */
    public static function <T> empty(): Stream<T> {
        Iterator<T> iterator = new EmptyIterator<T>();
        return new StreamImpl<T>(iterator);
    }

    /**
     * Returns a sequential ordered stream of integers from startInclusive (inclusive)
     * to endExclusive (exclusive) by an incremental step of 1.
     *
     * @param startInclusive the (inclusive) initial value
     * @param endExclusive the exclusive upper bound
     * @return a sequential stream for the range of int elements
     */
    public static function range(int startInclusive, int endExclusive): Stream<Int> {
        Iterator<Int> iterator = new RangeIterator(startInclusive, endExclusive);
        return new StreamImpl<Int>(iterator);
    }

    /**
     * Returns a sequential ordered stream of integers from startInclusive (inclusive)
     * to endInclusive (inclusive) by an incremental step of 1.
     *
     * @param startInclusive the (inclusive) initial value
     * @param endInclusive the inclusive upper bound
     * @return a sequential stream for the range of int elements
     */
    public static function rangeClosed(int startInclusive, int endInclusive): Stream<Int> {
        Iterator<Int> iterator = new RangeIterator(startInclusive, endInclusive + 1);
        return new StreamImpl<Int>(iterator);
    }

    /**
     * Creates a stream from an iterable source (any collection that implements Iterable).
     *
     * @param iterable the iterable source
     * @return a stream of elements from the iterable
     */
    /**
     * The elements of first, then those of second (MYT-579). Lazy; both
     * streams are consumed.
     */
    public static function <T> concat(Stream<T> first, Stream<T> second): Stream<T> {
        if (first == null || second == null) {
            throw new IllegalArgumentException("Streams.concat: streams cannot be null");
        }
        Iterator<T> a = first.iterator();
        Iterator<T> b = second.iterator();
        return new StreamImpl<T>(new ConcatIterator<T>(a, b));
    }

    /**
     * Infinite stream seed, next(seed), next(next(seed)), ... (MYT-579). Each
     * value is computed when pulled; end it with limit or takeWhile.
     */
    public static function <T> iterate(T seed, Function<T, T> next): Stream<T> {
        if (next == null) {
            throw new IllegalArgumentException("Streams.iterate: next cannot be null");
        }
        return new StreamImpl<T>(new IterateIterator<T>(seed, next));
    }

    /**
     * Infinite stream of supplier.get() values, computed when pulled (MYT-579).
     */
    public static function <T> generate(Supplier<T> supplier): Stream<T> {
        if (supplier == null) {
            throw new IllegalArgumentException("Streams.generate: supplier cannot be null");
        }
        return new StreamImpl<T>(new GenerateIterator<T>(supplier));
    }

    public static function <T> fromIterable(Iterable<T> iterable): Stream<T> {
        if (iterable == null) {
            throw new IllegalArgumentException("Streams.fromIterable: iterable cannot be null");
        }
        Iterator<T> iterator = iterable.iterator();
        return new StreamImpl<T>(iterator);
    }
}

// ==================== Helper Iterator Implementations ====================

/**
 * Iterator that wraps an array for stream creation.
 */
class ArrayStreamIterator<T> implements Iterator<T> {
    private T[] array;
    private int index;

    constructor(T[] array) {
        this.array = array;
        this.index = 0;
    }

    public function hasNext(): bool {
        return this.index < this.array.length;
    }

    public function next(): T {
        if (this.index >= this.array.length) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        T element = this.array[this.index];
        this.index = this.index + 1;
        return element;
    }

    public function close(): void {
        // Nothing to close for array iterator
    }
}

/**
 * Iterator for Streams::concat: first's elements, then second's.
 */
class ConcatIterator<T> implements Iterator<T> {
    private Iterator<T> first;
    private Iterator<T> second;

    constructor(Iterator<T> first, Iterator<T> second) {
        this.first = first;
        this.second = second;
    }

    public function hasNext(): bool {
        return this.first.hasNext() || this.second.hasNext();
    }

    public function next(): T {
        if (this.first.hasNext()) {
            return this.first.next();
        }
        if (this.second.hasNext()) {
            return this.second.next();
        }
        throw new NoSuchElementException("Iterator has no more elements");
    }

    public function close(): void {
        this.first.close();
        this.second.close();
    }
}

/**
 * Iterator for Streams::iterate: infinite, computes each value when pulled.
 */
class IterateIterator<T> implements Iterator<T> {
    private T current;
    private Function<T, T> step;
    private bool started;

    constructor(T seed, Function<T, T> step) {
        this.current = seed;
        this.step = step;
        this.started = false;
    }

    public function hasNext(): bool {
        return true;
    }

    public function next(): T {
        if (this.started) {
            this.current = this.step.apply(this.current);
        }
        this.started = true;
        return this.current;
    }

    public function close(): void {
    }
}

/**
 * Iterator for Streams::generate: infinite supplier.get() values.
 */
class GenerateIterator<T> implements Iterator<T> {
    private Supplier<T> supplier;

    constructor(Supplier<T> supplier) {
        this.supplier = supplier;
    }

    public function hasNext(): bool {
        return true;
    }

    public function next(): T {
        return this.supplier.get();
    }

    public function close(): void {
    }
}

/**
 * Iterator that represents an empty stream.
 */
class EmptyIterator<T> implements Iterator<T> {
    constructor() {
        // Empty constructor
    }

    public function hasNext(): bool {
        return false;
    }

    public function next(): T {
        throw new NoSuchElementException("Iterator has no more elements");
    }

    public function close(): void {
        // Nothing to close
    }
}

/**
 * Iterator that generates a range of integers (boxed as Int per MYT-360 —
 * the Stream<T>/Iterator<T> contract requires a class type argument).
 */
class RangeIterator implements Iterator<Int> {
    private int current;
    private int end;

    constructor(int start, int end) {
        this.current = start;
        this.end = end;
    }

    public function hasNext(): bool {
        return this.current < this.end;
    }

    public function next(): Int {
        if (this.current >= this.end) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        int value = this.current;
        this.current = this.current + 1;
        return new Int(value);
    }

    public function close(): void {
        // Nothing to close
    }
}
