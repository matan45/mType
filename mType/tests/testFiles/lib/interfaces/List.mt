// List<T> - Ordered collection with positional access

import * from "../Collection.mt";
import * from "../Iterator.mt";
import * from "../functional/Comparator.mt";

interface List<T> extends Collection<T> {
    function get(int index): T;
    function set(int index, T item): void;
    function removeAt(int index): bool;
    function indexOf(T item): int;
    function lastIndexOf(T item): int;
    function first(): T;
    function last(): T;
    function reverse(): void;

    // ===== MYT-574 =====
    // Inserts at index, shifting later elements right; index == size()
    // appends. IndexOutOfBoundsException when index < 0 or index > size().
    function insert(int index, T item): void;

    // A new list (a copy, not a view) with the elements in [fromIndex,
    // toIndex). IndexOutOfBoundsException on a bad range.
    function subList(int fromIndex, int toIndex): List<T>;

    // Sorts in place with the comparator (sortWith is the older name)
    function sort(Comparator<T> comparator): void;

    // The first / last element, or null when the list is empty
    function firstOrNull(): T?;
    function lastOrNull(): T?;
}
