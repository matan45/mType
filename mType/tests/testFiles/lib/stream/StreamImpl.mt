// StreamImpl<T> - the one Stream implementation, and the iterators its
// operations wrap around their source.
//
// FAIL-LOUD, LAZY CONTRACT (MYT-572):
//   * Every operation, intermediate or terminal, marks its stream consumed;
//     a second operation on the same stream throws IllegalStateException
//     ("Stream has already been operated upon or closed").
//   * Arguments are checked when the operation is called: a null function
//     argument, or a negative limit/skip, throws IllegalArgumentException and
//     leaves the stream unconsumed.
//   * Nothing runs before a terminal operation. sorted drains its
//     upstream on the first pull; filter and distinct never read ahead of
//     their consumer (in filter(p).limit(k), p runs on no element after the
//     k-th match).
//   * Every terminal operation closes the source in a finally block.
//   * Iterators throw NoSuchElementException past the end.
//
// IMPORT RULE: nothing under lib/stream/ may import a collection, List or
// Collection. Every collection imports this file, and any import cycle is an
// error (services/ImportResolver.cpp).
//
// NAMES THE RUNTIME READS (MYT-569): ArrayIteratorHelper lives in
// ../iterators/ArrayIteratorHelper.mt (MYT-572) and is imported here so that
// every script that imports a collection or a stream has it registered.

import * from "../Iterator.mt";
import * from "../functional/Function.mt";
import * from "../functional/Predicate.mt";
import * from "../functional/Consumer.mt";
import * from "../functional/BinaryOperator.mt";
import * from "../functional/BiFunction.mt";
import * from "../functional/ToIntFunction.mt";
import * from "../functional/ToFloatFunction.mt";
import * from "../functional/Comparator.mt";
import * from "../interfaces/Comparable.mt";
import * from "Stream.mt";
import * from "Collector.mt";
import * from "../functional/Supplier.mt";
import * from "../exceptions/IllegalArgumentException.mt";
import * from "../exceptions/IllegalStateException.mt";
import * from "../exceptions/NoSuchElementException.mt";
import * from "../exceptions/UnsupportedOperationException.mt";
import * from "../exceptions/ClassCastException.mt";
import * from "../utils/SortUtils.mt";
import * from "../iterators/StreamFlatMappingIterator.mt";
import * from "../iterators/ArrayIteratorHelper.mt";

/**
 * Internal implementation of the Stream interface.
 * Uses a lazy evaluation pipeline where operations are accumulated and only
 * executed when a terminal operation is invoked.
 *
 * @param T the type of stream elements
 */
class StreamImpl<T> implements Stream<T> {
    private Iterator<T> source;
    private bool consumed;

    /**
     * Creates a new stream from an iterator.
     *
     * @param iterator the source iterator
     */
    constructor(Iterator<T> iterator) {
        this.source = iterator;
        this.consumed = false;
    }

    /**
     * Marks this stream consumed. A stream can be operated on once: by one
     * intermediate operation, which hands its source to the new stream, or by
     * one terminal operation.
     */
    private function consume(): void {
        if (this.consumed) {
            throw new IllegalStateException("Stream has already been operated upon or closed");
        }
        this.consumed = true;
    }

    // ==================== Intermediate Operations ====================

    public function filter(Predicate<T> predicate): Stream<T> {
        if (predicate == null) {
            throw new IllegalArgumentException("Stream.filter: predicate cannot be null");
        }
        this.consume();
        return new StreamImpl<T>(new FilteringIterator<T>(this.source, predicate));
    }

    public function <R> map(Function<T, R> mapper): Stream<R> {
        if (mapper == null) {
            throw new IllegalArgumentException("Stream.map: mapper cannot be null");
        }
        this.consume();
        return new StreamImpl<R>(new MappingIterator<T, R>(this.source, mapper));
    }

    public function <R> flatMap(Function<T, Stream<R>> mapper): Stream<R> {
        if (mapper == null) {
            throw new IllegalArgumentException("Stream.flatMap: mapper cannot be null");
        }
        this.consume();
        return new StreamImpl<R>(new StreamFlatMappingIterator<T, R>(this.source, mapper));
    }

    public function distinct(): Stream<T> {
        this.consume();
        return new StreamImpl<T>(new DistinctIterator<T>(this.source));
    }

    // Natural order (MYT-576): the elements must implement Comparable; the
    // sort throws ClassCastException naming the first element that does not.
    // Lazy and stable, like sorted(Comparator).
    public function sorted(): Stream<T> {
        this.consume();
        return new StreamImpl<T>(new SortingIterator<T>(this.source, new NaturalOrderComparator<T>()));
    }

    // Lazy: the upstream is drained and sorted on the first pull (MYT-572).
    public function sorted(Comparator<T> comparator): Stream<T> {
        if (comparator == null) {
            throw new IllegalArgumentException("Stream.sorted: comparator cannot be null");
        }
        this.consume();
        return new StreamImpl<T>(new SortingIterator<T>(this.source, comparator));
    }

    public function limit(int maxSize): Stream<T> {
        if (maxSize < 0) {
            throw new IllegalArgumentException("Stream.limit: maxSize must not be negative, was " + maxSize);
        }
        this.consume();
        return new StreamImpl<T>(new LimitingIterator<T>(this.source, maxSize));
    }

    public function skip(int n): Stream<T> {
        if (n < 0) {
            throw new IllegalArgumentException("Stream.skip: n must not be negative, was " + n);
        }
        this.consume();
        return new StreamImpl<T>(new SkippingIterator<T>(this.source, n));
    }

    public function peek(Consumer<T> action): Stream<T> {
        if (action == null) {
            throw new IllegalArgumentException("Stream.peek: action cannot be null");
        }
        this.consume();
        return new StreamImpl<T>(new PeekingIterator<T>(this.source, action));
    }

    // ==================== Terminal Operations ====================

    public function forEach(Consumer<T> action): void {
        if (action == null) {
            throw new IllegalArgumentException("Stream.forEach: action cannot be null");
        }
        this.consume();
        try {
            while (this.source.hasNext()) {
                action.accept(this.source.next());
            }
        } finally {
            this.source.close();
        }
    }

    public function toArray(): T[] {
        this.consume();
        try {
            return StreamSupport::drain<T>(this.source);
        } finally {
            this.source.close();
        }
    }

    public function reduce(BinaryOperator<T> accumulator): T? {
        if (accumulator == null) {
            throw new IllegalArgumentException("Stream.reduce: accumulator cannot be null");
        }
        this.consume();
        try {
            if (!this.source.hasNext()) {
                return null;
            }
            T result = this.source.next();
            while (this.source.hasNext()) {
                result = accumulator.apply(result, this.source.next());
            }
            return result;
        } finally {
            this.source.close();
        }
    }

    public function reduce(T identity, BinaryOperator<T> accumulator): T {
        if (accumulator == null) {
            throw new IllegalArgumentException("Stream.reduce: accumulator cannot be null");
        }
        this.consume();
        try {
            T result = identity;
            while (this.source.hasNext()) {
                result = accumulator.apply(result, this.source.next());
            }
            return result;
        } finally {
            this.source.close();
        }
    }

    public function count(): int {
        this.consume();
        try {
            int count = 0;
            while (this.source.hasNext()) {
                this.source.next();
                count = count + 1;
            }
            return count;
        } finally {
            this.source.close();
        }
    }

    public function anyMatch(Predicate<T> predicate): bool {
        if (predicate == null) {
            throw new IllegalArgumentException("Stream.anyMatch: predicate cannot be null");
        }
        this.consume();
        try {
            while (this.source.hasNext()) {
                if (predicate.test(this.source.next())) {
                    return true;
                }
            }
            return false;
        } finally {
            this.source.close();
        }
    }

    public function allMatch(Predicate<T> predicate): bool {
        if (predicate == null) {
            throw new IllegalArgumentException("Stream.allMatch: predicate cannot be null");
        }
        this.consume();
        try {
            while (this.source.hasNext()) {
                if (!predicate.test(this.source.next())) {
                    return false;
                }
            }
            return true;
        } finally {
            this.source.close();
        }
    }

    public function noneMatch(Predicate<T> predicate): bool {
        if (predicate == null) {
            throw new IllegalArgumentException("Stream.noneMatch: predicate cannot be null");
        }
        this.consume();
        try {
            while (this.source.hasNext()) {
                if (predicate.test(this.source.next())) {
                    return false;
                }
            }
            return true;
        } finally {
            this.source.close();
        }
    }

    public function min(Comparator<T> comparator): T? {
        if (comparator == null) {
            throw new IllegalArgumentException("Stream.min: comparator cannot be null");
        }
        this.consume();
        try {
            if (!this.source.hasNext()) {
                return null;
            }
            T minElement = this.source.next();
            while (this.source.hasNext()) {
                T element = this.source.next();
                if (comparator.compare(element, minElement) < 0) {
                    minElement = element;
                }
            }
            return minElement;
        } finally {
            this.source.close();
        }
    }

    public function max(Comparator<T> comparator): T? {
        if (comparator == null) {
            throw new IllegalArgumentException("Stream.max: comparator cannot be null");
        }
        this.consume();
        try {
            if (!this.source.hasNext()) {
                return null;
            }
            T maxElement = this.source.next();
            while (this.source.hasNext()) {
                T element = this.source.next();
                if (comparator.compare(element, maxElement) > 0) {
                    maxElement = element;
                }
            }
            return maxElement;
        } finally {
            this.source.close();
        }
    }

    // ==================== MYT-579 intermediates ====================

    public function takeWhile(Predicate<T> predicate): Stream<T> {
        if (predicate == null) {
            throw new IllegalArgumentException("Stream.takeWhile: predicate cannot be null");
        }
        this.consume();
        return new StreamImpl<T>(new TakeWhileIterator<T>(this.source, predicate));
    }

    public function dropWhile(Predicate<T> predicate): Stream<T> {
        if (predicate == null) {
            throw new IllegalArgumentException("Stream.dropWhile: predicate cannot be null");
        }
        this.consume();
        return new StreamImpl<T>(new DropWhileIterator<T>(this.source, predicate));
    }

    public function <K> distinctBy(Function<T, K> keyFn): Stream<T> {
        if (keyFn == null) {
            throw new IllegalArgumentException("Stream.distinctBy: keyFn cannot be null");
        }
        this.consume();
        return new StreamImpl<T>(new DistinctByIterator<T, K>(this.source, keyFn));
    }

    public function <K extends Comparable<K>> sortedBy(Function<T, K> keyFn): Stream<T> {
        if (keyFn == null) {
            throw new IllegalArgumentException("Stream.sortedBy: keyFn cannot be null");
        }
        this.consume();
        return new StreamImpl<T>(new SortingIterator<T>(this.source, new KeyComparator<T, K>(keyFn)));
    }

    public function <U, R> zip(Stream<U> other, BiFunction<T, U, R> combiner): Stream<R> {
        if (other == null) {
            throw new IllegalArgumentException("Stream.zip: other cannot be null");
        }
        if (combiner == null) {
            throw new IllegalArgumentException("Stream.zip: combiner cannot be null");
        }
        this.consume();
        Iterator<U> otherSource = other.iterator();
        return new StreamImpl<R>(new ZipIterator<T, U, R>(this.source, otherSource, combiner));
    }

    public function chunk(int size): Stream<T[]> {
        if (size <= 0) {
            throw new IllegalArgumentException("Stream.chunk: size must be positive, was " + size);
        }
        this.consume();
        return new StreamImpl<T[]>(new ChunkIterator<T>(this.source, size));
    }

    public function iterator(): Iterator<T> {
        this.consume();
        return this.source;
    }

    // ==================== MYT-578 ====================

    // Does not reflect on R (through an interface receiver R is never bound in
    // the callee, MYT-597): it only returns what the collector built.
    public function <R> collect(Collector<T, R> collector): R {
        if (collector == null) {
            throw new IllegalArgumentException("Stream.collect: collector cannot be null");
        }
        this.consume();
        try {
            while (this.source.hasNext()) {
                collector.accumulate(this.source.next());
            }
        } finally {
            this.source.close();
        }
        return collector.finish();
    }

    // ==================== MYT-577 terminals ====================

    public function findFirst(): T? {
        this.consume();
        try {
            if (this.source.hasNext()) {
                return this.source.next();
            }
            return null;
        } finally {
            this.source.close();
        }
    }

    public function <R> fold(R identity, BiFunction<R, T, R> accumulator): R {
        if (accumulator == null) {
            throw new IllegalArgumentException("Stream.fold: accumulator cannot be null");
        }
        this.consume();
        try {
            R result = identity;
            while (this.source.hasNext()) {
                result = accumulator.apply(result, this.source.next());
            }
            return result;
        } finally {
            this.source.close();
        }
    }

    public function <K extends Comparable<K>> minBy(Function<T, K> keyFn): T? {
        if (keyFn == null) {
            throw new IllegalArgumentException("Stream.minBy: keyFn cannot be null");
        }
        this.consume();
        try {
            if (!this.source.hasNext()) {
                return null;
            }
            T best = this.source.next();
            K bestKey = keyFn.apply(best);
            while (this.source.hasNext()) {
                T element = this.source.next();
                K key = keyFn.apply(element);
                if (key.compareTo(bestKey) < 0) {
                    best = element;
                    bestKey = key;
                }
            }
            return best;
        } finally {
            this.source.close();
        }
    }

    public function <K extends Comparable<K>> maxBy(Function<T, K> keyFn): T? {
        if (keyFn == null) {
            throw new IllegalArgumentException("Stream.maxBy: keyFn cannot be null");
        }
        this.consume();
        try {
            if (!this.source.hasNext()) {
                return null;
            }
            T best = this.source.next();
            K bestKey = keyFn.apply(best);
            while (this.source.hasNext()) {
                T element = this.source.next();
                K key = keyFn.apply(element);
                if (key.compareTo(bestKey) > 0) {
                    best = element;
                    bestKey = key;
                }
            }
            return best;
        } finally {
            this.source.close();
        }
    }

    public function sumInt(ToIntFunction<T> f): int {
        if (f == null) {
            throw new IllegalArgumentException("Stream.sumInt: f cannot be null");
        }
        this.consume();
        try {
            int total = 0;
            while (this.source.hasNext()) {
                total = total + f.applyAsInt(this.source.next());
            }
            return total;
        } finally {
            this.source.close();
        }
    }

    public function sumFloat(ToFloatFunction<T> f): float {
        if (f == null) {
            throw new IllegalArgumentException("Stream.sumFloat: f cannot be null");
        }
        this.consume();
        try {
            float total = 0.0;
            while (this.source.hasNext()) {
                total = total + f.applyAsFloat(this.source.next());
            }
            return total;
        } finally {
            this.source.close();
        }
    }

    public function average(ToFloatFunction<T> f): float {
        if (f == null) {
            throw new IllegalArgumentException("Stream.average: f cannot be null");
        }
        this.consume();
        try {
            float total = 0.0;
            float n = 0.0;
            while (this.source.hasNext()) {
                total = total + f.applyAsFloat(this.source.next());
                n = n + 1.0;
            }
            if (n == 0.0) {
                throw new NoSuchElementException("Stream.average: stream is empty");
            }
            return total / n;
        } finally {
            this.source.close();
        }
    }

    public function joinToString(string separator): string {
        this.consume();
        try {
            string out = "";
            bool first = true;
            while (this.source.hasNext()) {
                T element = this.source.next();
                if (!first) {
                    out = out + separator;
                }
                out = out + element.toString();
                first = false;
            }
            return out;
        } finally {
            this.source.close();
        }
    }
}

/**
 * Helpers shared by the stream operations.
 */
class StreamSupport {
    /**
     * Pulls every remaining element of an iterator into an array, in order.
     * Does not close the iterator.
     */
    public static function <T> drain(Iterator<T> source): T[] {
        T[] buffer = new T[16];
        int size = 0;
        while (source.hasNext()) {
            if (size >= buffer.length) {
                T[] grown = new T[buffer.length * 2];
                for (int i = 0; i < size; i++) {
                    grown[i] = buffer[i];
                }
                buffer = grown;
            }
            buffer[size] = source.next();
            size = size + 1;
        }
        T[] result = new T[size];
        for (int i = 0; i < size; i++) {
            result[i] = buffer[i];
        }
        return result;
    }
}

// ==================== Specialized Iterator Implementations ====================

/**
 * Iterator that filters elements based on a predicate. It pulls from its
 * source only in hasNext()/next(), and only until it holds one matching
 * element, so the predicate never runs ahead of the consumer (MYT-572).
 */
class FilteringIterator<T> implements Iterator<T> {
    private Iterator<T> source;
    private Predicate<T> predicate;
    private T buffered;
    private bool hasBuffered;

    constructor(Iterator<T> source, Predicate<T> predicate) {
        this.source = source;
        this.predicate = predicate;
        this.hasBuffered = false;
    }

    public function hasNext(): bool {
        while (!this.hasBuffered && this.source.hasNext()) {
            T candidate = this.source.next();
            if (this.predicate.test(candidate)) {
                this.buffered = candidate;
                this.hasBuffered = true;
            }
        }
        return this.hasBuffered;
    }

    public function next(): T {
        if (!this.hasNext()) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        this.hasBuffered = false;
        return this.buffered;
    }

    public function close(): void {
        this.source.close();
    }
}

/**
 * Iterator that maps elements using a function.
 */
class MappingIterator<T, R> implements Iterator<R> {
    private Iterator<T> source;
    private Function<T, R> mapper;

    constructor(Iterator<T> source, Function<T, R> mapper) {
        this.source = source;
        this.mapper = mapper;
    }

    public function hasNext(): bool {
        return this.source.hasNext();
    }

    public function next(): R {
        T element = this.source.next();
        return this.mapper.apply(element);
    }

    public function close(): void {
        this.source.close();
    }
}

/**
 * Set of values seen so far, compared with equals and hashCode (MYT-579), for
 * distinct / distinctBy. An open-addressing table like HashSet's; it cannot be
 * a HashSet because HashSet imports this file (any import cycle is an error).
 */
class SeenSet<T> {
    private T[] slots;
    private bool[] used;
    private int[] hashes;
    private int capacity;
    private int count;

    constructor() {
        this.capacity = 16;
        this.slots = new T[this.capacity];
        this.used = new bool[this.capacity];
        this.hashes = new int[this.capacity];
        this.count = 0;
    }

    // Adds item; true if it was not there yet.
    public function add(T item): bool {
        int hash = item.hashCode();
        int mask = this.capacity - 1;
        int idx = hash & mask;
        while (this.used[idx]) {
            if (this.hashes[idx] == hash && this.slots[idx].equals(item)) {
                return false;
            }
            idx = (idx + 1) & mask;
        }
        this.slots[idx] = item;
        this.used[idx] = true;
        this.hashes[idx] = hash;
        this.count = this.count + 1;
        if (this.count * 4 > this.capacity * 3) {
            this.grow();
        }
        return true;
    }

    private function grow(): void {
        T[] oldSlots = this.slots;
        bool[] oldUsed = this.used;
        int[] oldHashes = this.hashes;
        int oldCapacity = this.capacity;
        this.capacity = this.capacity * 2;
        this.slots = new T[this.capacity];
        this.used = new bool[this.capacity];
        this.hashes = new int[this.capacity];
        int mask = this.capacity - 1;
        for (int i = 0; i < oldCapacity; i++) {
            if (oldUsed[i]) {
                int idx = oldHashes[i] & mask;
                while (this.used[idx]) {
                    idx = (idx + 1) & mask;
                }
                this.slots[idx] = oldSlots[i];
                this.used[idx] = true;
                this.hashes[idx] = oldHashes[i];
            }
        }
    }
}

/**
 * Iterator that skips elements equal (equals/hashCode) to an earlier one.
 * Holds at most one element ahead of its consumer and pulls only from
 * hasNext()/next() (MYT-572). Linear time (MYT-579; it used == and a scan).
 */
class DistinctIterator<T> implements Iterator<T> {
    private Iterator<T> source;
    private SeenSet<T> seen;
    private T buffered;
    private bool hasBuffered;

    constructor(Iterator<T> source) {
        this.source = source;
        this.seen = new SeenSet<T>();
        this.hasBuffered = false;
    }

    public function hasNext(): bool {
        while (!this.hasBuffered && this.source.hasNext()) {
            T candidate = this.source.next();
            if (this.seen.add(candidate)) {
                this.buffered = candidate;
                this.hasBuffered = true;
            }
        }
        return this.hasBuffered;
    }

    public function next(): T {
        if (!this.hasNext()) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        this.hasBuffered = false;
        return this.buffered;
    }

    public function close(): void {
        this.source.close();
    }
}

/**
 * Iterator for distinctBy: the first element of each distinct key.
 */
class DistinctByIterator<T, K> implements Iterator<T> {
    private Iterator<T> source;
    private Function<T, K> keyFn;
    private SeenSet<K> seen;
    private T buffered;
    private bool hasBuffered;

    constructor(Iterator<T> source, Function<T, K> keyFn) {
        this.source = source;
        this.keyFn = keyFn;
        this.seen = new SeenSet<K>();
        this.hasBuffered = false;
    }

    public function hasNext(): bool {
        while (!this.hasBuffered && this.source.hasNext()) {
            T candidate = this.source.next();
            if (this.seen.add(this.keyFn.apply(candidate))) {
                this.buffered = candidate;
                this.hasBuffered = true;
            }
        }
        return this.hasBuffered;
    }

    public function next(): T {
        if (!this.hasNext()) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        this.hasBuffered = false;
        return this.buffered;
    }

    public function close(): void {
        this.source.close();
    }
}

/**
 * Iterator for takeWhile: stops pulling at the first rejected element.
 */
class TakeWhileIterator<T> implements Iterator<T> {
    private Iterator<T> source;
    private Predicate<T> predicate;
    private T buffered;
    private bool hasBuffered;
    private bool done;

    constructor(Iterator<T> source, Predicate<T> predicate) {
        this.source = source;
        this.predicate = predicate;
        this.hasBuffered = false;
        this.done = false;
    }

    public function hasNext(): bool {
        if (!this.hasBuffered && !this.done) {
            if (this.source.hasNext()) {
                T candidate = this.source.next();
                if (this.predicate.test(candidate)) {
                    this.buffered = candidate;
                    this.hasBuffered = true;
                } else {
                    this.done = true;
                }
            } else {
                this.done = true;
            }
        }
        return this.hasBuffered;
    }

    public function next(): T {
        if (!this.hasNext()) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        this.hasBuffered = false;
        return this.buffered;
    }

    public function close(): void {
        this.source.close();
    }
}

/**
 * Iterator for dropWhile: on the first pull, skips while the predicate accepts.
 */
class DropWhileIterator<T> implements Iterator<T> {
    private Iterator<T> source;
    private Predicate<T> predicate;
    private T buffered;
    private bool hasBuffered;
    private bool dropping;

    constructor(Iterator<T> source, Predicate<T> predicate) {
        this.source = source;
        this.predicate = predicate;
        this.hasBuffered = false;
        this.dropping = true;
    }

    public function hasNext(): bool {
        if (this.hasBuffered) {
            return true;
        }
        while (this.dropping && this.source.hasNext()) {
            T candidate = this.source.next();
            if (!this.predicate.test(candidate)) {
                this.dropping = false;
                this.buffered = candidate;
                this.hasBuffered = true;
                return true;
            }
        }
        this.dropping = false;
        if (this.source.hasNext()) {
            this.buffered = this.source.next();
            this.hasBuffered = true;
        }
        return this.hasBuffered;
    }

    public function next(): T {
        if (!this.hasNext()) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        this.hasBuffered = false;
        return this.buffered;
    }

    public function close(): void {
        this.source.close();
    }
}

/**
 * Iterator for zip: pairs from two sources in step; ends with the shorter.
 */
class ZipIterator<T, U, R> implements Iterator<R> {
    private Iterator<T> left;
    private Iterator<U> right;
    private BiFunction<T, U, R> combiner;

    constructor(Iterator<T> left, Iterator<U> right, BiFunction<T, U, R> combiner) {
        this.left = left;
        this.right = right;
        this.combiner = combiner;
    }

    public function hasNext(): bool {
        return this.left.hasNext() && this.right.hasNext();
    }

    public function next(): R {
        if (!this.hasNext()) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        T a = this.left.next();
        U b = this.right.next();
        return this.combiner.apply(a, b);
    }

    public function close(): void {
        this.left.close();
        this.right.close();
    }
}

/**
 * Iterator for chunk: arrays of `size` elements, the last one shorter.
 */
class ChunkIterator<T> implements Iterator<T[]> {
    private Iterator<T> source;
    private int size;

    constructor(Iterator<T> source, int size) {
        this.source = source;
        this.size = size;
    }

    public function hasNext(): bool {
        return this.source.hasNext();
    }

    public function next(): T[] {
        if (!this.source.hasNext()) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        T[] buffer = new T[this.size];
        int n = 0;
        while (n < this.size && this.source.hasNext()) {
            buffer[n] = this.source.next();
            n = n + 1;
        }
        if (n == this.size) {
            return buffer;
        }
        T[] last = new T[n];
        for (int i = 0; i < n; i++) {
            last[i] = buffer[i];
        }
        return last;
    }

    public function close(): void {
        this.source.close();
    }
}

/**
 * Comparator for sortedBy: compares keyFn(a) with keyFn(b) in natural order.
 */
class KeyComparator<T, K extends Comparable<K>> implements Comparator<T> {
    private Function<T, K> keyFn;

    constructor(Function<T, K> keyFn) {
        this.keyFn = keyFn;
    }

    public function compare(T a, T b): int {
        return this.keyFn.apply(a).compareTo(this.keyFn.apply(b));
    }
}

/**
 * Iterator that sorts its source lazily: the source is drained and sorted on
 * the first hasNext()/next(), not when sorted(Comparator) is called (MYT-572).
 */
class SortingIterator<T> implements Iterator<T> {
    private Iterator<T> source;
    private Comparator<T> comparator;
    private T[] sorted;
    private int index;
    private bool drained;

    constructor(Iterator<T> source, Comparator<T> comparator) {
        this.source = source;
        this.comparator = comparator;
        this.sorted = new T[0];
        this.index = 0;
        this.drained = false;
    }

    private function drainOnce(): void {
        if (!this.drained) {
            this.sorted = StreamSupport::drain<T>(this.source);
            SortUtils::sort(this.sorted, this.comparator);
            this.drained = true;
        }
    }

    public function hasNext(): bool {
        this.drainOnce();
        return this.index < this.sorted.length;
    }

    public function next(): T {
        this.drainOnce();
        if (this.index >= this.sorted.length) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        T element = this.sorted[this.index];
        this.index = this.index + 1;
        return element;
    }

    public function close(): void {
        this.source.close();
    }
}

/**
 * Natural order for Stream.sorted() (MYT-576). An element that does not
 * implement Comparable fails with ClassCastException; its toString() names the
 * class for objects that keep the default one ("Plain@1234").
 */
class NaturalOrderComparator<T> implements Comparator<T> {
    constructor() {
    }

    public function compare(T a, T b): int {
        if (!(a isClassOf Comparable)) {
            throw new ClassCastException("Stream.sorted: element " + a.toString() + " does not implement Comparable");
        }
        if (!(b isClassOf Comparable)) {
            throw new ClassCastException("Stream.sorted: element " + b.toString() + " does not implement Comparable");
        }
        // Raw: a Dog of a Stream<Dog> may be a Comparable<Animal>.
        Comparable<T> left = (Comparable) a;
        return left.compareTo(b);
    }
}

/**
 * Iterator that limits the number of elements. Once maxSize elements have
 * been returned it no longer touches its source.
 */
class LimitingIterator<T> implements Iterator<T> {
    private Iterator<T> source;
    private int maxSize;
    private int count;

    constructor(Iterator<T> source, int maxSize) {
        this.source = source;
        this.maxSize = maxSize;
        this.count = 0;
    }

    public function hasNext(): bool {
        return this.count < this.maxSize && this.source.hasNext();
    }

    public function next(): T {
        if (this.count >= this.maxSize) {
            throw new NoSuchElementException("Iterator has no more elements");
        }
        this.count = this.count + 1;
        return this.source.next();
    }

    public function close(): void {
        this.source.close();
    }
}

/**
 * Iterator that skips the first n elements.
 */
class SkippingIterator<T> implements Iterator<T> {
    private Iterator<T> source;
    private int skipCount;
    private bool skipped;

    constructor(Iterator<T> source, int skipCount) {
        this.source = source;
        this.skipCount = skipCount;
        this.skipped = false;
    }

    private function performSkip(): void {
        int i = 0;
        while (i < this.skipCount && this.source.hasNext()) {
            this.source.next();
            i = i + 1;
        }
        this.skipped = true;
    }

    public function hasNext(): bool {
        if (!this.skipped) {
            this.performSkip();
        }
        return this.source.hasNext();
    }

    public function next(): T {
        if (!this.skipped) {
            this.performSkip();
        }
        return this.source.next();
    }

    public function close(): void {
        this.source.close();
    }
}

/**
 * Iterator that performs an action on each element as it passes through.
 */
class PeekingIterator<T> implements Iterator<T> {
    private Iterator<T> source;
    private Consumer<T> action;

    constructor(Iterator<T> source, Consumer<T> action) {
        this.source = source;
        this.action = action;
    }

    public function hasNext(): bool {
        return this.source.hasNext();
    }

    public function next(): T {
        T element = this.source.next();
        this.action.accept(element);
        return element;
    }

    public function close(): void {
        this.source.close();
    }
}
