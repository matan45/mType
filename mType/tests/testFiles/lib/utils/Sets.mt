// Sets (MYT-588): factories for Set<T>: Sets::of<Int>([1, 2, 3]).
//
// of / empty / copyOf return UNMODIFIABLE sets over a private LinkedHashSet,
// so they iterate in the order of the items. of rejects a duplicate item with
// IllegalArgumentException (as Java's Set.of); copyOf drops duplicates (as
// Java's Set.copyOf). unmodifiable(set) is a read-only VIEW.
//
// Imports collections; nothing in the library imports this file.
import * from "../collections/LinkedHashSet.mt";
import * from "../collections/UnmodifiableSet.mt";
import * from "../interfaces/Set.mt";
import * from "../Iterable.mt";
import * from "../Iterator.mt";
import * from "../exceptions/IllegalArgumentException.mt";

class Sets {
    public static function <T> of(T[] items): Set<T> {
        if (items == null) {
            throw new IllegalArgumentException("Sets.of: items cannot be null");
        }
        LinkedHashSet<T> copy = new LinkedHashSet<T>();
        for (T item : items) {
            if (!copy.add(item)) {
                throw new IllegalArgumentException("Sets.of: duplicate element " + item.toString());
            }
        }
        return new UnmodifiableSet<T>(copy);
    }

    public static function <T> empty(): Set<T> {
        return new UnmodifiableSet<T>(new LinkedHashSet<T>());
    }

    public static function <T> copyOf(Iterable<T> items): Set<T> {
        if (items == null) {
            throw new IllegalArgumentException("Sets.copyOf: items cannot be null");
        }
        LinkedHashSet<T> copy = new LinkedHashSet<T>();
        copy.addRange(items);
        return new UnmodifiableSet<T>(copy);
    }

    public static function <T> unmodifiable(Set<T> set): Set<T> {
        if (set == null) {
            throw new IllegalArgumentException("Sets.unmodifiable: set cannot be null");
        }
        return new UnmodifiableSet<T>(set);
    }
}
