// AbstractCollection<T> - behaviour shared by every collection, written once (MYT-573).
//
// RULES FOR THE ABSTRACT BASES (AbstractCollection, AbstractList, AbstractSet,
// AbstractMap):
//   1. A base declares no fields. Storage, constructors and the primitives the
//      runtime detects by name (constants/StdlibContract.hpp) stay in the
//      concrete class. The JSON deserialiser builds collections without running
//      a constructor, and a bare read of a field inherited from a generic parent
//      fails (MYT-498), so a base has no state of its own.
//   2. A base body calls only public methods of its interface (size, iterator,
//      toArray, add, contains, get, put, getKeys, getValues, ...) and the
//      protected factory its subclass provides (newEmptySet / newEmptyList,
//      which no native store intercepts). The native
//      hash store intercepts the public ones by name on HashMap/HashSet (MYT-570), so a
//      base body is correct on store-backed and script-backed instances alike.
// A base imports only interfaces and exceptions, never a concrete collection,
// so it adds no import cycle.
//
// Extended by: AbstractList (ArrayList, LinkedList), AbstractSet (HashSet),
// ArrayQueue and Stack.
import * from "../../lib/Collection.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/Iterable.mt";
import * from "../../lib/functional/Consumer.mt";
import * from "../../lib/functional/Predicate.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/StreamImpl.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

abstract class AbstractCollection<T> implements Collection<T> {
    // ===== Primitives every concrete collection provides =====
    public abstract function add(T item): bool;
    public abstract function remove(T item): bool;
    public abstract function clear(): void;
    public abstract function contains(T item): bool;
    public abstract function size(): int;
    public abstract function iterator(): Iterator<T>;
    public abstract function toArray(): T[];

    // ===== Written once =====

    public function isEmpty(): bool {
        return this.size() == 0;
    }

    public function stream(): Stream<T> {
        return new StreamImpl<T>(this.iterator());
    }

    // Calls action on every element in iteration order (MYT-574).
    public function forEach(Consumer<T> action): void {
        if (action == null) {
            throw new IllegalArgumentException("Collection.forEach: action cannot be null");
        }
        Iterator<T> it = this.iterator();
        while (it.hasNext()) {
            action.accept(it.next());
        }
    }

    // Removes every element the filter accepts, from a snapshot, through
    // remove(); true if any was removed. ArrayList overrides it with an
    // in-place pass.
    public function removeIf(Predicate<T> filter): bool {
        if (filter == null) {
            throw new IllegalArgumentException("Collection.removeIf: filter cannot be null");
        }
        bool changed = false;
        T[] items = this.toArray();
        for (T item : items) {
            if (filter.test(item)) {
                this.remove(item);
                changed = true;
            }
        }
        return changed;
    }

    // Adds a snapshot of items through add(); true if any add changed the
    // collection. Safe when items is this collection.
    public function addRange(Iterable<T> items): bool {
        if (items == null) {
            throw new IllegalArgumentException("Collection.addRange: items cannot be null");
        }
        bool changed = false;
        T[] snapshot = items.toArray();
        for (T item : snapshot) {
            if (this.add(item)) {
                changed = true;
            }
        }
        return changed;
    }

    public function containsAll(Iterable<T> items): bool {
        if (items == null) {
            throw new IllegalArgumentException("Collection.containsAll: items cannot be null");
        }
        T[] wanted = items.toArray();
        for (T item : wanted) {
            if (!this.contains(item)) {
                return false;
            }
        }
        return true;
    }

    // Removes every element equal to one of items (all occurrences); true if
    // any was removed. Reads a snapshot of items, so xs.removeAll(xs) empties xs.
    public function removeAll(Iterable<T> items): bool {
        if (items == null) {
            throw new IllegalArgumentException("Collection.removeAll: items cannot be null");
        }
        T[] unwanted = items.toArray();
        bool changed = false;
        T[] mine = this.toArray();
        for (T item : mine) {
            if (this.arrayHas(unwanted, item)) {
                this.remove(item);
                changed = true;
            }
        }
        return changed;
    }

    // Keeps only the elements contained in items; true if any was removed.
    public function retainAll(Collection<T> items): bool {
        if (items == null) {
            throw new IllegalArgumentException("Collection.retainAll: items cannot be null");
        }
        T[] wanted = items.toArray();
        bool changed = false;
        T[] mine = this.toArray();
        for (T item : mine) {
            if (!this.arrayHas(wanted, item)) {
                this.remove(item);
                changed = true;
            }
        }
        return changed;
    }

    // Linear membership test over an array with equals (a snapshot of an
    // Iterable, which has no contains()).
    private function arrayHas(T[] items, T item): bool {
        for (T candidate : items) {
            if (candidate.equals(item)) {
                return true;
            }
        }
        return false;
    }

    // Adds every element of the array, in order, through add().
    public function addAll(T[] items): void {
        for (T item : items) {
            this.add(item);
        }
    }

    // Ordered hash over the iteration order: 31 * h + hash(element), starting at
    // 1. AbstractSet overrides it with an order-independent sum.
    public function hashCode(): int {
        int hash = 1;
        Iterator<T> it = this.iterator();
        while (it.hasNext()) {
            hash = 31 * hash + hashCode(it.next());
        }
        return hash;
    }

    // "[a, b, c]" in iteration order; "[]" when empty.
    public function toString(): string {
        string out = "[";
        bool first = true;
        Iterator<T> it = this.iterator();
        while (it.hasNext()) {
            T item = it.next();
            if (!first) {
                out = out + ", ";
            }
            out = out + item.toString();
            first = false;
        }
        return out + "]";
    }
}
