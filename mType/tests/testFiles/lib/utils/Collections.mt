// Collections (MYT-588): static helpers over lists and collections, as Java's
// java.util.Collections: sort, binarySearch, shuffle, min, max, reverse,
// fill, frequency.
//
// min and max return T? (null for an empty collection), as the stream
// terminals do (MYT-577). shuffle takes a seeded Random instance, so the same
// seed always gives the same order.
//
// Imports no concrete collection.
import * from "../interfaces/List.mt";
import * from "../interfaces/Comparable.mt";
import * from "../Collection.mt";
import * from "../Iterator.mt";
import * from "../functional/Comparator.mt";
import * from "../functional/Comparators.mt";
import * from "../math/Random.mt";
import * from "../exceptions/IllegalArgumentException.mt";

class Collections {
    // Sorts the list in natural order, stably (List.sort).
    public static function <T extends Comparable<T>> sort(List<T> list): void {
        list.sort(Comparators::naturalOrder<T>());
    }

    // The index of key in a list sorted by comparator, or -(insertion point) - 1
    // when absent (the insertion point is where key would go).
    public static function <T> binarySearch(List<T> list, T key, Comparator<T> comparator): int {
        if (comparator == null) {
            throw new IllegalArgumentException("Collections.binarySearch: comparator cannot be null");
        }
        int low = 0;
        int high = list.size() - 1;
        while (low <= high) {
            int mid = (low + high) / 2;
            int c = comparator.compare(list.get(mid), key);
            if (c < 0) {
                low = mid + 1;
            } else if (c > 0) {
                high = mid - 1;
            } else {
                return mid;
            }
        }
        return -(low + 1);
    }

    // Fisher-Yates with the given generator: the same seed, the same order.
    public static function <T> shuffle(List<T> list, Random random): void {
        if (random == null) {
            throw new IllegalArgumentException("Collections.shuffle: random cannot be null");
        }
        for (int i = list.size() - 1; i > 0; i = i - 1) {
            int j = random.nextBelow(i + 1);
            T held = list.get(i);
            list.set(i, list.get(j));
            list.set(j, held);
        }
    }

    // The smallest element by comparator (the first among equals), or null.
    public static function <T> min(Collection<T> items, Comparator<T> comparator): T? {
        return Collections::extreme<T>(items, comparator, -1);
    }

    // The largest element by comparator (the first among equals), or null.
    public static function <T> max(Collection<T> items, Comparator<T> comparator): T? {
        return Collections::extreme<T>(items, comparator, 1);
    }

    public static function <T> reverse(List<T> list): void {
        list.reverse();
    }

    // Replaces every element with item.
    public static function <T> fill(List<T> list, T item): void {
        for (int i = 0; i < list.size(); i = i + 1) {
            list.set(i, item);
        }
    }

    // How many elements equal item.
    public static function <T> frequency(Collection<T> items, T item): int {
        if (item == null) {
            throw new IllegalArgumentException("Collections.frequency: item cannot be null");
        }
        int n = 0;
        Iterator<T> it = items.iterator();
        while (it.hasNext()) {
            if (it.next().equals(item)) {
                n = n + 1;
            }
        }
        return n;
    }

    // sign -1: the minimum, 1: the maximum.
    private static function <T> extreme(Collection<T> items, Comparator<T> comparator, int sign): T? {
        if (comparator == null) {
            throw new IllegalArgumentException("Collections.min/max: comparator cannot be null");
        }
        T? best = null;
        Iterator<T> it = items.iterator();
        while (it.hasNext()) {
            T candidate = it.next();
            if (best == null || comparator.compare(candidate, best) * sign > 0) {
                best = candidate;
            }
        }
        return best;
    }
}
