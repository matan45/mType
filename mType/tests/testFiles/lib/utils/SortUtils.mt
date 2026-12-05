/**
 * The library's one sort (MYT-576): a stable, iterative (bottom-up) merge sort.
 * Equal elements keep their input order, already-sorted and reversed inputs cost
 * O(n log n), and there is no recursion, so large inputs cannot overflow the
 * call stack (the recursive Lomuto quicksort this replaces did on sorted input
 * of ~10000 elements). Runs of 16 are insertion-sorted first.
 *
 * Used by List.sort / sortWith, Stream.sorted / sortedWith / sortedBy.
 */
import * from "../functional/Comparator.mt";
import * from "../exceptions/IllegalArgumentException.mt";

class SortUtils {
    /**
     * Sorts the array in place, stably, with the comparator.
     */
    public static function <T> sort(T[] array, Comparator<T> comparator): void {
        if (array == null) {
            return;
        }
        if (comparator == null) {
            throw new IllegalArgumentException("SortUtils.sort: comparator cannot be null");
        }
        sortRange(array, 0, array.length, comparator);
    }

    /**
     * Older name; sorts with the stable merge sort too.
     */
    public static function <T> quicksort(T[] array, Comparator<T> comparator): void {
        sort(array, comparator);
    }

    /**
     * Older name; sorts array[low..high] (inclusive) with the stable merge sort.
     */
    public static function <T> quicksortRange(T[] array, int low, int high, Comparator<T> comparator): void {
        if (low < high) {
            sortRange(array, low, high + 1, comparator);
        }
    }

    /**
     * Stable sort of array[first..limit) (limit exclusive).
     */
    private static function <T> sortRange(T[] array, int first, int limit, Comparator<T> comparator): void {
        int n = limit - first;
        if (n < 2) {
            return;
        }
        int run = 16;
        int start = first;
        while (start < limit) {
            int end = start + run;
            if (end > limit) {
                end = limit;
            }
            insertionSort(array, start, end, comparator);
            start = end;
        }
        if (n <= run) {
            return;
        }
        T[] buffer = new T[n];
        bool inBuffer = false;
        int width = run;
        while (width < n) {
            int left = 0;
            while (left < n) {
                int mid = left + width;
                if (mid > n) {
                    mid = n;
                }
                int right = left + 2 * width;
                if (right > n) {
                    right = n;
                }
                if (inBuffer) {
                    merge(buffer, 0, array, first, left, mid, right, comparator);
                } else {
                    merge(array, first, buffer, 0, left, mid, right, comparator);
                }
                left = right;
            }
            inBuffer = !inBuffer;
            width = width * 2;
        }
        if (inBuffer) {
            for (int i = 0; i < n; i++) {
                array[first + i] = buffer[i];
            }
        }
    }

    // Stable insertion sort of array[start..end).
    private static function <T> insertionSort(T[] array, int start, int end, Comparator<T> comparator): void {
        for (int i = start + 1; i < end; i++) {
            T item = array[i];
            int j = i - 1;
            while (j >= start && comparator.compare(array[j], item) > 0) {
                array[j + 1] = array[j];
                j = j - 1;
            }
            array[j + 1] = item;
        }
    }

    // Merges src[left..mid) and src[mid..right) (offsets relative to srcBase)
    // into dst at the same positions (relative to dstBase). On ties the left
    // run wins, which keeps the sort stable.
    private static function <T> merge(T[] src, int srcBase, T[] dst, int dstBase,
                                      int left, int mid, int right, Comparator<T> comparator): void {
        int i = left;
        int j = mid;
        int k = left;
        while (i < mid && j < right) {
            if (comparator.compare(src[srcBase + j], src[srcBase + i]) < 0) {
                dst[dstBase + k] = src[srcBase + j];
                j = j + 1;
            } else {
                dst[dstBase + k] = src[srcBase + i];
                i = i + 1;
            }
            k = k + 1;
        }
        while (i < mid) {
            dst[dstBase + k] = src[srcBase + i];
            i = i + 1;
            k = k + 1;
        }
        while (j < right) {
            dst[dstBase + k] = src[srcBase + j];
            j = j + 1;
            k = k + 1;
        }
    }

    /**
     * Sorts an int array ascending.
     */
    public static function quicksortInt(int[] array): void {
        if (array == null) {
            return;
        }
        for (int i = 1; i < array.length; i++) {
            int item = array[i];
            int j = i - 1;
            while (j >= 0 && array[j] > item) {
                array[j + 1] = array[j];
                j = j - 1;
            }
            array[j + 1] = item;
        }
    }
}
