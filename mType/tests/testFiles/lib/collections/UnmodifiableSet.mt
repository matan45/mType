// UnmodifiableSet<T> - a read-only view of a Set<T> (MYT-588).
//
// Reads (and the set algebra, which builds new sets) delegate to the wrapped
// set, so a change made through the set itself shows through the view. Every
// mutating method throws UnsupportedOperationException, whatever its
// arguments. Built by Sets::unmodifiable, and by Sets::of / empty / copyOf over
// a private copy.
//
// WRAPPER RULE: as UnmodifiableList.mt; no base class, every method of
// Set<T>, Collection<T> and Iterable<T> declared here.
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/functional/Consumer.mt";
import * from "../../lib/functional/Predicate.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/exceptions/UnsupportedOperationException.mt";

class UnmodifiableSet<T> implements Set<T> {
    Set<T> inner;

    public constructor(Set<T> inner) {
        this.inner = inner;
    }

    // ===== Reads: delegated =====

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
    public function union(Set<T> other): Set<T> { return this.inner.union(other); }
    public function intersection(Set<T> other): Set<T> { return this.inner.intersection(other); }
    public function difference(Set<T> other): Set<T> { return this.inner.difference(other); }
    public function isSubsetOf(Set<T> other): bool { return this.inner.isSubsetOf(other); }
    public function isSupersetOf(Set<T> other): bool { return this.inner.isSupersetOf(other); }

    // ===== Mutators: always throw =====

    public function add(T item): bool { throw this.refused("add"); }
    public function remove(T item): bool { throw this.refused("remove"); }
    public function clear(): void { throw this.refused("clear"); }
    public function addAll(T[] items): void { throw this.refused("addAll"); }
    public function removeIf(Predicate<T> filter): bool { throw this.refused("removeIf"); }
    public function addRange(Iterable<T> items): bool { throw this.refused("addRange"); }
    public function removeAll(Iterable<T> items): bool { throw this.refused("removeAll"); }
    public function retainAll(Collection<T> items): bool { throw this.refused("retainAll"); }

    private function refused(string operation): UnsupportedOperationException {
        return new UnsupportedOperationException("UnmodifiableSet." + operation + ": the set is read-only");
    }
}
