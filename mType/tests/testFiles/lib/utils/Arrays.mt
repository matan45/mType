// Arrays (MYT-588): static helpers over arrays, as Java's java.util.Arrays:
// asList, copyOf, copyOfRange, fill, indexOf.
//
// asList returns a new ArrayList holding the elements (a copy, not a
// fixed-size view of the array as in Java). copyOf pads with null when the
// new length is greater.
import * from "../collections/ArrayList.mt";
import * from "../interfaces/List.mt";
import * from "../exceptions/IllegalArgumentException.mt";
import * from "../exceptions/IndexOutOfBoundsException.mt";

class Arrays {
    public static function <T> asList(T[] items): List<T> {
        ArrayList<T> list = new ArrayList<T>(items.length);
        list.addAll(items);
        return list;
    }

    // The first newLength elements; null in the slots past the end of items.
    public static function <T> copyOf(T[] items, int newLength): T[] {
        if (newLength < 0) {
            throw new IllegalArgumentException("Arrays.copyOf: negative length " + newLength);
        }
        T[] result = new T[newLength];
        int n = items.length;
        if (newLength < n) {
            n = newLength;
        }
        for (int i = 0; i < n; i = i + 1) {
            result[i] = items[i];
        }
        return result;
    }

    // The elements in [fromIndex, toIndex).
    public static function <T> copyOfRange(T[] items, int fromIndex, int toIndex): T[] {
        if (fromIndex < 0 || toIndex > items.length || fromIndex > toIndex) {
            throw new IndexOutOfBoundsException("Arrays.copyOfRange: range [" + fromIndex + ", " + toIndex + ") out of bounds for length " + items.length);
        }
        T[] result = new T[toIndex - fromIndex];
        for (int i = fromIndex; i < toIndex; i = i + 1) {
            result[i - fromIndex] = items[i];
        }
        return result;
    }

    public static function <T> fill(T[] items, T value): void {
        for (int i = 0; i < items.length; i = i + 1) {
            items[i] = value;
        }
    }

    // The index of the first element equal to item, or -1.
    public static function <T> indexOf(T[] items, T item): int {
        for (int i = 0; i < items.length; i = i + 1) {
            T candidate = items[i];
            if (candidate == null) {
                if (item == null) {
                    return i;
                }
            } else if (item != null && candidate.equals(item)) {
                return i;
            }
        }
        return -1;
    }
}
