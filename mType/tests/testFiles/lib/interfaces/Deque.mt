// Deque<T> - Double-ended queue supporting element insertion/removal at both ends
// Can be used as both Stack (LIFO) and Queue (FIFO)
// Provides operations for both ends of the collection
//
// A Deque is a Queue (MYT-584): enqueue adds at the rear, dequeue / peek /
// peekOrNull work at the front, so any Deque can be held as a Queue<T>.

import * from "../Collection.mt";
import * from "../Iterator.mt";
import * from "../interfaces/Queue.mt";

interface Deque<T> extends Queue<T> {
    // ===== Front operations =====

    // Adds an element to the front of the deque
    function addFirst(T item): void;

    // Removes and returns the element at the front
    function removeFirst(): T;

    // Returns the element at the front without removing it
    function peekFirst(): T;

    // The element at the front, or null when the deque is empty (MYT-574)
    function peekFirstOrNull(): T?;

    // ===== Rear operations =====

    // Adds an element to the rear of the deque
    function addLast(T item): void;

    // Removes and returns the element at the rear
    function removeLast(): T;

    // Returns the element at the rear without removing it
    function peekLast(): T;

    // The element at the rear, or null when the deque is empty (MYT-574)
    function peekLastOrNull(): T?;

    // ===== Stack operations (LIFO) =====

    // Pushes an element onto the stack (alias for addFirst)
    function push(T item): void;

    // Pops an element from the stack (alias for removeFirst)
    function pop(): T;

    // ===== Inherited from Queue<T> (FIFO) =====
    // function enqueue(T item): void;   // adds to the rear (addLast)
    // function dequeue(): T;            // removes from the front (removeFirst)
    // function peek(): T;               // the front (peekFirst)
    // function peekOrNull(): T?;        // the front, or null when empty

    // ===== Inherited from Collection<T> =====
    // function add(T item): bool;  // Alias for addLast
    // function remove(T item): bool;
    // function contains(T item): bool;
    // function size(): int;
    // function isEmpty(): bool;
    // function clear(): void;
    // function addAll(T[] items): void;
    // function hashCode(): int;
    // function iterator(): Iterator<T>;
    // function toArray(): T[];
}
