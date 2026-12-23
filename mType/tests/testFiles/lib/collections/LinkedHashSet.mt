// LinkedHashSet<T> - a hash set that iterates in insertion order (MYT-585).
//
// Built on a LinkedHashMap<T, T> (each element maps to itself), so it shares
// its order rules: a new element goes to the end, adding an element that is
// already present keeps its position, and remove then add moves it to the
// end. Iteration, toArray, stream and toString follow that order.
//
// Elements are never null (IllegalArgumentException, as HashSet). Pure .mt:
// the native store attaches to the class named HashSet only.
//
// BASE (MYT-573): AbstractSet provides equals (any Set with the same elements,
// so a LinkedHashSet equals a HashSet with the same content), the matching
// hashCode and the set algebra (whose results are LinkedHashSets, through
// newEmptySet). AbstractCollection provides the rest.
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/collections/AbstractSet.mt";
import * from "../../lib/collections/LinkedHashMap.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

class LinkedHashSet<T> extends AbstractSet<T> implements Set<T> {
    LinkedHashMap<T, T> map;

    public constructor() {
        this.map = new LinkedHashMap<T, T>();
    }

    // False when the element is already present (its position is kept).
    @Override
    public function add(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("LinkedHashSet.add: element cannot be null");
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
            throw new IllegalArgumentException("LinkedHashSet.remove: element cannot be null");
        }
        return this.map.remove(item);
    }

    @Override
    public function contains(T item): bool {
        if (item == null) {
            throw new IllegalArgumentException("LinkedHashSet.contains: element cannot be null");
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

    // Insertion order.
    @Override
    public function toArray(): T[] {
        return this.map.getKeys();
    }

    @Override
    public function iterator(): Iterator<T> {
        return this.map.iterator();
    }

    // For the set algebra in AbstractSet (see AbstractSet.newEmptySet).
    @Override
    protected function newEmptySet(): Set<T> {
        return new LinkedHashSet<T>();
    }
}
