// Collection<T> - Common interface for all collections
// Provides core operations shared by List, Set, Queue, etc.
// Extends Iterable<T> to support enhanced for-loop syntax

import * from "Iterator.mt";
import * from "Iterable.mt";
import * from "functional/Consumer.mt";
import * from "functional/Predicate.mt";
import * from "stream/Stream.mt";

interface Collection<T> extends Iterable<T> {
    // ===== Core modification operations =====

    // Adds an element to this collection
    // Returns true if the collection changed (false for duplicates in Set)
    function add(T item): bool;

    // Removes the first occurrence of the specified element
    // Returns true if an element was removed
    function remove(T item): bool;

    // Removes all elements from this collection
    function clear(): void;

    // ===== Query operations =====

    // Returns true if this collection contains the specified element
    function contains(T item): bool;

    // Returns the number of elements in this collection
    function size(): int;

    // Returns true if this collection contains no elements.
    // Deprecated alias of isEmpty() (MYT-574); removed by MYT-583.
    function empty(): bool;

    // Returns true if this collection contains no elements (MYT-574)
    function isEmpty(): bool;

    // ===== Bulk operations =====

    // Adds all elements from the array to this collection
    function addAll(T[] items): void;

    // ===== MYT-574: bulk operations and iteration =====
    // Written once in AbstractCollection. The bulk operations read a snapshot
    // of their argument first, so the receiver may be the argument:
    // xs.removeAll(xs) empties xs, xs.addRange(xs) doubles it.

    // Calls action on every element, in iteration order
    function forEach(Consumer<T> action): void;

    // Removes every element the filter accepts; true if any was removed
    function removeIf(Predicate<T> filter): bool;

    // Adds every element of items (C#'s AddRange; addAll takes an array);
    // true if the collection changed
    function addRange(Iterable<T> items): bool;

    // True if every element of items is in this collection
    function containsAll(Iterable<T> items): bool;

    // Removes every element that is also in items; true if any was removed
    function removeAll(Iterable<T> items): bool;

    // Keeps only the elements that are also in items; true if any was removed
    function retainAll(Collection<T> items): bool;

    // A sequential stream over this collection's elements
    function stream(): Stream<T>;

    // ===== Object methods =====
    // Declared here so they resolve on Collection-typed receivers. Every class
    // already has them through Object; AbstractCollection / AbstractList /
    // AbstractSet implement them for the library collections (MYT-573).

    // Returns a hash code value for this collection
    function hashCode(): int;

    // Lists: equal elements in the same order; sets: the same elements; other
    // collections: the same instance
    function equals(Object other): bool;

    // "[a, b, c]" in iteration order
    function toString(): string;

    // ===== Inherited from Iterable<T> =====
    // function iterator(): Iterator<T>;
    // function toArray(): T[];
}
