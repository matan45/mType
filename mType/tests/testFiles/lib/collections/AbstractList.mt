// AbstractList<T> - behaviour shared by the lists, written once (MYT-573).
// Follows the rules in AbstractCollection.mt: no fields, public methods only.
//
// Provides indexOf / lastIndexOf through the iterator, and an ordered equals:
// two lists are equal when they hold equal elements in the same order, whatever
// their implementation (an ArrayList equals a LinkedList). hashCode is the
// ordered one from AbstractCollection, so it agrees with equals.
//
// Extended by: ArrayList (which keeps array-indexed indexOf / lastIndexOf as
// faster overrides), LinkedList.
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/collections/AbstractCollection.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/utils/SortUtils.mt";

abstract class AbstractList<T> extends AbstractCollection<T> implements List<T> {
    // ===== Primitives every concrete list provides =====
    public abstract function get(int index): T;
    public abstract function set(int index, T item): void;
    public abstract function removeAt(int index): bool;
    public abstract function first(): T;
    public abstract function last(): T;
    public abstract function reverse(): void;
    public abstract function insert(int index, T item): void;

    // An empty list of the same kind, for subList. Internal: public only
    // because a protected override called from the base class is rejected at
    // run time (MYT-623); make it protected once that is fixed.
    public abstract function newEmptyList(): List<T>;

    // ===== Written once =====

    public function indexOf(T item): int {
        if (item == null) {
            throw new IllegalArgumentException("List.indexOf: element cannot be null");
        }
        int index = 0;
        Iterator<T> it = this.iterator();
        while (it.hasNext()) {
            if (it.next().equals(item)) {
                return index;
            }
            index = index + 1;
        }
        return -1;
    }

    public function lastIndexOf(T item): int {
        if (item == null) {
            throw new IllegalArgumentException("List.lastIndexOf: element cannot be null");
        }
        T[] items = this.toArray();
        for (int i = items.length - 1; i >= 0; i = i - 1) {
            if (items[i].equals(item)) {
                return i;
            }
        }
        return -1;
    }

    // A copy of the elements in [fromIndex, toIndex) (MYT-574).
    public function subList(int fromIndex, int toIndex): List<T> {
        int n = this.size();
        if (fromIndex < 0 || toIndex > n || fromIndex > toIndex) {
            throw new IndexOutOfBoundsException("Range [" + fromIndex + ", " + toIndex + ") out of bounds for size " + n);
        }
        List<T> result = this.newEmptyList();
        int index = 0;
        Iterator<T> it = this.iterator();
        while (it.hasNext() && index < toIndex) {
            T item = it.next();
            if (index >= fromIndex) {
                result.add(item);
            }
            index = index + 1;
        }
        return result;
    }

    // Sorts in place, stably: the elements are copied out, sorted with the
    // shared SortUtils merge sort (MYT-576), and added back in order.
    public function sort(Comparator<T> comparator): void {
        if (comparator == null) {
            throw new IllegalArgumentException("List.sort: comparator cannot be null");
        }
        if (this.size() < 2) {
            return;
        }
        T[] items = this.toArray();
        SortUtils::sort(items, comparator);
        this.clear();
        for (T item : items) {
            this.add(item);
        }
    }

    // Older name of sort(Comparator); kept as an alias until MYT-583.
    public function sortWith(Comparator<T> comparator): void {
        this.sort(comparator);
    }

    public function firstOrNull(): T? {
        if (this.size() == 0) {
            return null;
        }
        return this.first();
    }

    public function lastOrNull(): T? {
        if (this.size() == 0) {
            return null;
        }
        return this.last();
    }

    // Equal to any List with equal elements in the same order.
    public function equals(Object other): bool {
        if (other == null || !(other isClassOf List)) {
            return false;
        }
        List<T> that = (List<T>) other;
        if (that.size() != this.size()) {
            return false;
        }
        Iterator<T> mine = this.iterator();
        Iterator<T> theirs = that.iterator();
        while (mine.hasNext()) {
            if (!mine.next().equals(theirs.next())) {
                return false;
            }
        }
        return true;
    }
}
