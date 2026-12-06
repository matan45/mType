// SortedSet<T> - a Set that keeps its elements sorted and answers "nearest
// element" questions (MYT-587). Iteration, toArray and stream run in sorted
// order. Implemented by TreeSet.

import * from "Set.mt";

interface SortedSet<T> extends Set<T> {
    // The smallest / largest element. NoSuchElementException when empty.
    function first(): T;
    function last(): T;

    // The greatest element <= item / the least element >= item, or null.
    function floor(T item): T?;
    function ceiling(T item): T?;

    // The greatest element < item / the least element > item, or null.
    function lower(T item): T?;
    function higher(T item): T?;
}
