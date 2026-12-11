import * from "../functional/Function.mt";
import * from "../functional/Predicate.mt";
import * from "../functional/Consumer.mt";
import * from "../functional/BinaryOperator.mt";
import * from "../functional/Comparator.mt";
import * from "../functional/BiFunction.mt";
import * from "../functional/ToIntFunction.mt";
import * from "../functional/ToFloatFunction.mt";
import * from "Collector.mt";
import * from "../Iterator.mt";

// IMPORT RULE (MYT-574): Collection.mt imports this file (Collection declares
// stream()), and every collection imports StreamImpl.mt. Any import cycle is an
// error (services/ImportResolver.cpp), so nothing under lib/stream/ that the
// library imports may import a collection, List or Collection, and Stream may
// not mention them in a signature. Results that need a collection go through
// Collector (MYT-578): Collector.mt imports no collection; Collectors.mt does,
// and only scripts import it.

/**
 * A sequence of elements supporting sequential aggregate operations.
 * Streams provide a functional-style API for processing collections with operations
 * like filter, map, reduce, etc.
 *
 * Streams are lazy - intermediate operations are not executed until a terminal
 * operation is invoked.
 *
 * @param T the type of the stream elements
 *
 * Example (type arguments are classes; the lambda arrow is ->):
 *   ArrayList<Int> list = ...;
 *   Int[] result = list.stream()
 *       .filter(x -> x.getValue() > 0)
 *       .map<Int>(x -> new Int(x.getValue() * 2))
 *       .sorted()
 *       .toArray();
 */
interface Stream<T> {
    // ==================== Intermediate Operations ====================
    // These operations return a new Stream and are lazily evaluated

    /**
     * Returns a stream consisting of the elements of this stream that match
     * the given predicate.
     *
     * @param predicate a predicate to apply to each element to determine if it
     *                  should be included
     * @return the new stream
     */
    function filter(Predicate<T> predicate): Stream<T>;

    /**
     * Returns a stream consisting of the results of applying the given
     * function to the elements of this stream.
     *
     * @param mapper a function to apply to each element
     * @return the new stream
     */
    function <R> map(Function<T, R> mapper): Stream<R>;

    /**
     * Returns a stream consisting of the results of replacing each element of
     * this stream with the contents of a mapped stream produced by applying
     * the provided mapping function to each element.
     *
     * @param mapper a function to apply to each element which produces a stream
     *               of new values
     * @return the new stream
     */
    function <R> flatMap(Function<T, Stream<R>> mapper): Stream<R>;

    /**
     * Returns a stream consisting of the distinct elements (according to
     * Object.equals()) of this stream.
     *
     * @return the new stream
     */
    function distinct(): Stream<T>;

    /**
     * Returns a stream consisting of the elements of this stream, sorted
     * according to natural order.
     *
     * @return the new stream
     */
    function sorted(): Stream<T>;

    /**
     * Returns a stream consisting of the elements of this stream, sorted
     * according to the provided comparator (MYT-582: the Java-shaped overload).
     *
     * @param comparator a comparator to be used to compare stream elements
     * @return the new stream
     */
    function sorted(Comparator<T> comparator): Stream<T>;

    /**
     * Returns a stream consisting of the elements of this stream, truncated
     * to be no longer than maxSize in length.
     *
     * @param maxSize the number of elements the stream should be limited to
     * @return the new stream
     */
    function limit(int maxSize): Stream<T>;

    /**
     * Returns a stream consisting of the remaining elements of this stream
     * after discarding the first n elements.
     *
     * @param n the number of leading elements to skip
     * @return the new stream
     */
    function skip(int n): Stream<T>;

    /**
     * Returns a stream consisting of the elements of this stream, additionally
     * performing the provided action on each element as elements are consumed
     * from the resulting stream.
     *
     * @param action a non-interfering action to perform on the elements as
     *               they are consumed from the stream
     * @return the new stream
     */
    function peek(Consumer<T> action): Stream<T>;

    // ==================== Terminal Operations ====================
    // These operations trigger the stream pipeline execution

    /**
     * Performs an action for each element of this stream.
     *
     * @param action a non-interfering action to perform on the elements
     */
    function forEach(Consumer<T> action): void;

    /**
     * Returns an array containing the elements of this stream.
     *
     * @return an array containing the elements of this stream
     */
    function toArray(): T[];

    /**
     * Performs a reduction on the elements of this stream, using an
     * associative accumulation function, and returns the reduced value.
     *
     * @param accumulator an associative function for combining two values
     * @return the result of the reduction, or null if the stream is empty (MYT-577: T?)
     */
    function reduce(BinaryOperator<T> accumulator): T?;

    /**
     * Performs a reduction on the elements of this stream, using the provided
     * identity value and an associative accumulation function, and returns the
     * reduced value.
     *
     * @param identity the identity value for the accumulating function
     * @param accumulator an associative function for combining two values
     * @return the result of the reduction (MYT-582: the Java-shaped overload)
     */
    function reduce(T identity, BinaryOperator<T> accumulator): T;

    /**
     * Returns the count of elements in this stream.
     *
     * @return the count of elements in this stream
     */
    function count(): int;

    /**
     * Returns whether any elements of this stream match the provided predicate.
     *
     * @param predicate a predicate to apply to elements of this stream
     * @return true if any elements of the stream match the provided predicate,
     *         otherwise false
     */
    function anyMatch(Predicate<T> predicate): bool;

    /**
     * Returns whether all elements of this stream match the provided predicate.
     *
     * @param predicate a predicate to apply to elements of this stream
     * @return true if either all elements of the stream match the provided
     *         predicate or the stream is empty, otherwise false
     */
    function allMatch(Predicate<T> predicate): bool;

    /**
     * Returns whether no elements of this stream match the provided predicate.
     *
     * @param predicate a predicate to apply to elements of this stream
     * @return true if either no elements of the stream match the provided
     *         predicate or the stream is empty, otherwise false
     */
    function noneMatch(Predicate<T> predicate): bool;

    /**
     * Returns the minimum element of this stream according to the provided
     * comparator.
     *
     * @param comparator a comparator to compare elements of this stream
     * @return the minimum element of this stream, or null if the stream is empty (MYT-577: T?)
     */
    function min(Comparator<T> comparator): T?;

    /**
     * Returns the maximum element of this stream according to the provided
     * comparator.
     *
     * @param comparator a comparator to compare elements of this stream
     * @return the maximum element of this stream, or null if the stream is empty (MYT-577: T?)
     */
    function max(Comparator<T> comparator): T?;

    // ==================== MYT-577 terminals ====================
    // "No result" is null (T?), never Optional; check before use.

    // The first element, or null when the stream is empty. Pulls one element.
    function findFirst(): T?;

    // Reduces to any type, starting from identity (Kotlin's fold; reduce with an
    // identity needs interface overloads, MYT-581/582).
    function <R> fold(R identity, BiFunction<R, T, R> accumulator): R;

    // The element with the smallest / largest key, the first among ties; null
    // when empty. K must implement Comparable<K> (the bound is on StreamImpl:
    // an interface method's generic bound does not parse, MYT-593).
    function <K> minBy(Function<T, K> keyFn): T?;
    function <K> maxBy(Function<T, K> keyFn): T?;

    // Sums accumulated in a primitive; 0 on an empty stream.
    function sumInt(ToIntFunction<T> f): int;
    function sumFloat(ToFloatFunction<T> f): float;

    // Arithmetic mean; NoSuchElementException on an empty stream (float? does
    // not exist).
    function average(ToFloatFunction<T> f): float;

    // The elements' toString() joined with separator; "" when empty.
    function joinToString(string separator): string;

    // ==================== MYT-579 intermediates ====================
    // Lazy, mark this stream consumed, check their arguments when called.

    // The elements up to (not including) the first one the predicate rejects;
    // stops pulling there.
    function takeWhile(Predicate<T> predicate): Stream<T>;

    // Skips the elements up to the first one the predicate rejects, then passes
    // that one and every later element.
    function dropWhile(Predicate<T> predicate): Stream<T>;

    // The first element of each distinct key (keys compared with equals and
    // hashCode), in encounter order.
    function <K> distinctBy(Function<T, K> keyFn): Stream<T>;

    // Stable sort by a key that implements Comparable (bound on StreamImpl,
    // MYT-593); drains its upstream on the first pull.
    function <K> sortedBy(Function<T, K> keyFn): Stream<T>;

    // combiner(a, b) for pairs taken from both streams in step; ends with the
    // shorter one and consumes `other`.
    function <U, R> zip(Stream<U> other, BiFunction<T, U, R> combiner): Stream<R>;

    // Arrays of `size` elements, the last one shorter; size <= 0 throws
    // IllegalArgumentException. An array, not a List: Stream.mt may not mention
    // List (import rule above).
    function chunk(int size): Stream<T[]>;

    // Terminal: the stream's remaining elements as an Iterator (for zip,
    // concat and hand-written loops). The caller closes it.
    function iterator(): Iterator<T>;

    // ==================== MYT-578 ====================
    // Feeds every element to the collector, then returns collector.finish().
    // Through a Stream<T> receiver R is erased (not inferred): write the
    // target type on the variable, e.g.
    //   List<Int> xs = s.collect(Collectors::toList<Int>());
    function <R> collect(Collector<T, R> collector): R;
}
