// UnmodifiableList<T> - a read-only view of a List<T> (MYT-588).
//
// Every read delegates to the wrapped list, so a change made through the
// list itself shows through the view. Every mutating method throws
// UnsupportedOperationException, whatever its arguments (as Java's
// Collections.unmodifiableList). Built by Lists::unmodifiable, and by
// Lists::of / empty / copyOf over a private copy.
//
// WRAPPER RULE: this class extends no base class and declares every method of
// List<T>, Collection<T> and Iterable<T> itself. A method added to one of
// those interfaces must be added here (and to UnmodifiableSet / Map): the
// implements-check rejects the class until it is, and
// collections/pass/unmodifiableWrappersCoverInterface.mt checks by reflection
// that no interface method is left to an inherited default.
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/functional/Consumer.mt";
import * from "../../lib/functional/Predicate.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/exceptions/UnsupportedOperationException.mt";

class UnmodifiableList<T> implements List<T> {
    List<T> inner;

    public constructor(List<T> inner) {
        this.inner = inner;
    }

    // ===== Reads: delegated =====

    public function get(int index): T { return this.inner.get(index); }
    public function indexOf(T item): int { return this.inner.indexOf(item); }
    public function lastIndexOf(T item): int { return this.inner.lastIndexOf(item); }
    public function first(): T { return this.inner.first(); }
    public function last(): T { return this.inner.last(); }
    public function firstOrNull(): T? { return this.inner.firstOrNull(); }
    public function lastOrNull(): T? { return this.inner.lastOrNull(); }
    public function contains(T item): bool { return this.inner.contains(item); }
    public function size(): int { return this.inner.size(); }
    public function isEmpty(): bool { return this.inner.isEmpty(); }
    public function forEach(Consumer<T> action): void { this.inner.forEach(action); }
    public function containsAll(Iterable<T> items): bool { return this.inner.containsAll(items); }
    public function stream(): Stream<T> { return this.inner.stream(); }
    public function iterator(): Iterator<T> { return this.inner.iterator(); }
    public function toArray(): T[] { return this.inner.toArray(); }
    @Override
    public function hashCode(): int { return this.inner.hashCode(); }
    @Override
    public function equals(Object other): bool { return this.inner.equals(other); }
    @Override
    public function toString(): string { return this.inner.toString(); }

    // A read-only view of the copied range.
    public function subList(int fromIndex, int toIndex): List<T> {
        return new UnmodifiableList<T>(this.inner.subList(fromIndex, toIndex));
    }

    // ===== Mutators: always throw =====

    public function add(T item): bool { throw this.refused("add"); }
    public function add(int index, T item): void { throw this.refused("add"); }
    public function set(int index, T item): void { throw this.refused("set"); }
    public function remove(T item): bool { throw this.refused("remove"); }
    public function removeAt(int index): T { throw this.refused("removeAt"); }
    public function clear(): void { throw this.refused("clear"); }
    public function addAll(T[] items): void { throw this.refused("addAll"); }
    public function removeIf(Predicate<T> filter): bool { throw this.refused("removeIf"); }
    public function addRange(Iterable<T> items): bool { throw this.refused("addRange"); }
    public function removeAll(Iterable<T> items): bool { throw this.refused("removeAll"); }
    public function retainAll(Collection<T> items): bool { throw this.refused("retainAll"); }
    public function reverse(): void { throw this.refused("reverse"); }
    public function sort(Comparator<T> comparator): void { throw this.refused("sort"); }

    private function refused(string operation): UnsupportedOperationException {
        return new UnsupportedOperationException("UnmodifiableList." + operation + ": the list is read-only");
    }
}
