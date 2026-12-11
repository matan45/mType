// Lists (MYT-588): factories for List<T>. Interfaces cannot hold static
// methods, so List.of lives here: Lists::of<Int>([1, 2, 3]).
//
// of / empty / copyOf return UNMODIFIABLE lists over a private copy, as Java's
// List.of / List.copyOf: every mutating method throws
// UnsupportedOperationException. unmodifiable(list) is a read-only VIEW: later
// changes to `list` show through it.
//
// There is no varargs syntax: an array literal stands in, and in this typed
// position it boxes its elements (Lists::of<Int>([1, 2, 3]) holds Ints).
//
// This file imports collections and nothing in the library imports it, so it
// adds no import cycle.
import * from "../collections/ArrayList.mt";
import * from "../collections/UnmodifiableList.mt";
import * from "../interfaces/List.mt";
import * from "../Iterable.mt";
import * from "../Iterator.mt";
import * from "../exceptions/IllegalArgumentException.mt";

class Lists {
    // An unmodifiable list of the items, in order. A null item throws.
    public static function <T> of(T[] items): List<T> {
        if (items == null) {
            throw new IllegalArgumentException("Lists.of: items cannot be null");
        }
        ArrayList<T> copy = new ArrayList<T>(items.length);
        copy.addAll(items);
        return new UnmodifiableList<T>(copy);
    }

    // An unmodifiable empty list.
    public static function <T> empty(): List<T> {
        return new UnmodifiableList<T>(new ArrayList<T>(0));
    }

    // An unmodifiable copy of the items, in iteration order.
    public static function <T> copyOf(Iterable<T> items): List<T> {
        if (items == null) {
            throw new IllegalArgumentException("Lists.copyOf: items cannot be null");
        }
        ArrayList<T> copy = new ArrayList<T>();
        copy.addRange(items);
        return new UnmodifiableList<T>(copy);
    }

    // A read-only view of the list.
    public static function <T> unmodifiable(List<T> list): List<T> {
        if (list == null) {
            throw new IllegalArgumentException("Lists.unmodifiable: list cannot be null");
        }
        return new UnmodifiableList<T>(list);
    }
}
