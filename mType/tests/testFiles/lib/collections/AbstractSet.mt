// AbstractSet<T> - behaviour shared by the sets, written once (MYT-573).
// Follows the rules in AbstractCollection.mt: no fields, public methods only.
//
// Provides an unordered equals (two sets are equal when they hold the same
// elements), the matching order-independent hashCode (sum of element hashes),
// and the five set-algebra methods. The algebra builds its result through
// newEmptySet(), which the concrete set implements, so this file imports no
// concrete collection.
//
// Extended by: HashSet.
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/collections/AbstractCollection.mt";

abstract class AbstractSet<T> extends AbstractCollection<T> implements Set<T> {
    // An empty set of the same kind, for the set-algebra results. Protected:
    // only this base calls it (MYT-630; MYT-623 lets the base call a
    // protected override).
    protected abstract function newEmptySet(): Set<T>;

    // ===== Written once =====

    // Order-independent: the sum of the element hashes, so equal sets hash alike.
    @Override
    public function hashCode(): int {
        int hash = 0;
        T[] items = this.toArray();
        for (T element : items) {
            hash = hash + hashCode(element);
        }
        return hash;
    }

    // Equal to any Set with the same elements, in any order.
    @Override
    public function equals(Object other): bool {
        if (other == null || !(other isClassOf Set)) {
            return false;
        }
        // Raw: a set of another type argument can be equal too.
        Set<T> that = (Set) other;
        if (that.size() != this.size()) {
            return false;
        }
        T[] theirs = that.toArray();
        for (T element : theirs) {
            if (!this.contains(element)) {
                return false;
            }
        }
        return true;
    }

    public function union(Set<T> other): Set<T> {
        Set<T> result = this.newEmptySet();
        T[] mine = this.toArray();
        for (T element : mine) {
            result.add(element);
        }
        T[] theirs = other.toArray();
        for (T element : theirs) {
            result.add(element);
        }
        return result;
    }

    public function intersection(Set<T> other): Set<T> {
        Set<T> result = this.newEmptySet();
        T[] mine = this.toArray();
        for (T element : mine) {
            if (other.contains(element)) {
                result.add(element);
            }
        }
        return result;
    }

    public function difference(Set<T> other): Set<T> {
        Set<T> result = this.newEmptySet();
        T[] mine = this.toArray();
        for (T element : mine) {
            if (!other.contains(element)) {
                result.add(element);
            }
        }
        return result;
    }

    public function isSubsetOf(Set<T> other): bool {
        T[] mine = this.toArray();
        for (T element : mine) {
            if (!other.contains(element)) {
                return false;
            }
        }
        return true;
    }

    public function isSupersetOf(Set<T> other): bool {
        return other.isSubsetOf(this);
    }
}
