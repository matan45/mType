// TreeSet<T> - a sorted set (MYT-587), built on a TreeMap<T, T> (each element
// maps to itself), so it shares the AVL tree, its O(log n) costs and its
// rules: iteration, toArray, stream and toString run in sorted order, and
// elements the comparator calls equal are the same element.
//
// Construction: new TreeSet<T>(comparator), or TreeSet::natural<U>() for
// elements that implement Comparable.
//
// FAIL-LOUD CONTRACT (as MYT-571): a null element or comparator throws
// IllegalArgumentException; first/last on an empty set throw
// NoSuchElementException.
//
// JSON: not serialisable (the comparator is a function value, so
// Json.serialize throws UnsupportedOperationException).
//
// BASE (MYT-573): AbstractSet provides equals (any Set with the same elements:
// a TreeSet equals a HashSet with the same content), hashCode and the set
// algebra (whose results are TreeSets with the same comparator).
import * from "../../lib/interfaces/SortedSet.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/collections/AbstractSet.mt";
import * from "../../lib/collections/TreeMap.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";

class TreeSet<T> extends AbstractSet<T> implements SortedSet<T> {
    TreeMap<T, T> map;
    Comparator<T> comparator;

    public constructor(Comparator<T> comparator) {
        if (comparator == null) {
            throw new IllegalArgumentException("TreeSet: comparator cannot be null");
        }
        this.comparator = comparator;
        this.map = new TreeMap<T, T>(comparator);
    }

    // A set in natural order (U implements Comparable<U>).
    public static function <U extends Comparable<U>> natural(): TreeSet<U> {
        return new TreeSet<U>(Comparators::naturalOrder<U>());
    }

    // False when an equal element is already present.
    @Override
    public function add(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("TreeSet.add: element cannot be null");
        }
        if (this.map.containsKey(item)) {
            return false;
        }
        this.map.put(item, item);
        return true;
    }

    @Override
    public function remove(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("TreeSet.remove: element cannot be null");
        }
        return this.map.remove(item);
    }

    @Override
    public function contains(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("TreeSet.contains: element cannot be null");
        }
        return this.map.containsKey(item);
    }

    @Override
    public function size(): int {
        return this.map.size();
    }

    @Override
    public function clear(): void {
        this.map.clear();
    }

    // Ascending order.
    @Override
    public function toArray(): T[] {
        return this.map.getKeys();
    }

    @Override
    public function iterator(): Iterator<T> {
        return this.map.iterator();
    }

    // ===== SortedSet =====

    public function first(): T {
        if (this.map.size() == 0) {
            throw new NoSuchElementException("TreeSet.first: set is empty");
        }
        return this.map.firstKey();
    }

    public function last(): T {
        if (this.map.size() == 0) {
            throw new NoSuchElementException("TreeSet.last: set is empty");
        }
        return this.map.lastKey();
    }

    public function floor(T item): T? {
        return this.map.floorKey(item);
    }

    public function ceiling(T item): T? {
        return this.map.ceilingKey(item);
    }

    public function lower(T item): T? {
        return this.map.lowerKey(item);
    }

    public function higher(T item): T? {
        return this.map.higherKey(item);
    }

    // The tree's height; for tests and diagnostics.
    public function height(): int {
        return this.map.height();
    }

    // For the set algebra in AbstractSet (see AbstractSet.newEmptySet).
    @Override
    protected function newEmptySet(): Set<T> {
        return new TreeSet<T>(this.comparator);
    }
}
