/**
 * Factories for Comparator (MYT-576). Static because interfaces have no default
 * or static methods (MYT-590).
 *
 * Example:
 *   ArrayList<Person> people = ...;
 *   people.sort(Comparators::comparing<Person, String>(p -> p.name));
 *   people.sort(Comparators::thenComparing<Person>(
 *       Comparators::comparing<Person, Int>(p -> new Int(p.age)),
 *       Comparators::comparing<Person, String>(p -> p.name)));
 */
import * from "Comparator.mt";
import * from "Function.mt";
import * from "../interfaces/Comparable.mt";
import * from "../exceptions/IllegalArgumentException.mt";

class Comparators {
    // Ascending natural order (compareTo).
    public static function <T extends Comparable<T>> naturalOrder(): Comparator<T> {
        return (a, b) -> a.compareTo(b);
    }

    // Descending natural order.
    public static function <T extends Comparable<T>> reverseOrder(): Comparator<T> {
        return (a, b) -> b.compareTo(a);
    }

    // Orders by a key extracted with keyFn, in the key's natural order.
    public static function <T, K extends Comparable<K>> comparing(Function<T, K> keyFn): Comparator<T> {
        if (keyFn == null) {
            throw new IllegalArgumentException("Comparators.comparing: keyFn cannot be null");
        }
        return (a, b) -> keyFn.apply(a).compareTo(keyFn.apply(b));
    }

    // The opposite order of base.
    public static function <T> reversed(Comparator<T> base): Comparator<T> {
        if (base == null) {
            throw new IllegalArgumentException("Comparators.reversed: base cannot be null");
        }
        return (a, b) -> base.compare(b, a);
    }

    // Orders by first, then by second among the elements first finds equal.
    public static function <T> thenComparing(Comparator<T> first, Comparator<T> second): Comparator<T> {
        if (first == null || second == null) {
            throw new IllegalArgumentException("Comparators.thenComparing: comparators cannot be null");
        }
        return (a, b) -> {
            int c = first.compare(a, b);
            if (c != 0) {
                return c;
            }
            return second.compare(a, b);
        };
    }
}
