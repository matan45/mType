// List<T> - Ordered collection with positional access

import * from "../Collection.mt";
import * from "../Iterator.mt";
import * from "../functional/Comparator.mt";

interface List<T> extends Collection<T> {
    function get(int index): T;
    function set(int index, T item): void;
    // Removes and returns the element at index (MYT-583: was bool).
    function removeAt(int index): T;
    function indexOf(T item): int;
    function lastIndexOf(T item): int;
    function first(): T;
    function last(): T;
    function reverse(): void;

    // ===== MYT-574 / MYT-582 =====
    // Inserts at index, shifting later elements right; index == size()
    // appends. IndexOutOfBoundsException when index < 0 or index > size().
    // An arity overload of Collection.add(T) (MYT-581); insert was the
    // older name (removed by MYT-583).
    function add(int index, T item): void;

    // A new list (a copy, not a view) with the elements in [fromIndex,
    // toIndex). IndexOutOfBoundsException on a bad range.
    function subList(int fromIndex, int toIndex): List<T>;

    // Sorts in place with the comparator, stably
    function sort(Comparator<T> comparator): void;

    // The first / last element, or null when the list is empty
    function firstOrNull(): T?;
    function lastOrNull(): T?;
}
