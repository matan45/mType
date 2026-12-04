// MYT-568: baseline for list sorting before the MYT-573 base-class refactor.
// TARGET: ~0.3-1s JIT-on.
// Path: ArrayList.sortWith(Comparator) -> SortUtils::quicksort, a recursive
// last-pivot Lomuto quicksort (lib/utils/SortUtils.mt:24-49), with a lambda
// comparator. Three inputs:
//   - random:   Park-Miller LCG values, recursion depth ~O(log n);
//   - sorted:   already ascending, recursion depth = n + ~5 frames and
//               n(n-1)/2 compares (the quicksort worst case);
//   - reversed: descending, same depth and compare count as sorted.
// DEEP_N for sorted/reversed stays far below the VM call-depth limit (10000,
// constants/ExecutionMode.hpp); the >10000 sorted case is measured by
// list_sort_sorted_probe.mt and recorded in docs/bench-baseline.md.
// DEEP_N = 300 x 4 rounds rather than one deeper sort: with the JIT on,
// per-call cost grows with recursion depth (MYT-618; 8x slower than
// --no-jit at depth 1000), which would swamp the sort cost this baseline is
// meant to track. The depth scaling is recorded in docs/bench-baseline.md.
// Each phase returns a position-weighted checksum, or -1 if the result is
// not in ascending order.

import * from "../lib/collections/ArrayList.mt";
import * from "../lib/functional/Comparator.mt";
import * from "../lib/primitives/Int.mt";

function sortedChecksum(ArrayList<Int> xs): int {
    int w = 0;
    int prev = -1;
    int i = 0;
    for (Int x : xs) {
        int v = x.getValue();
        if (v < prev) {
            return -1;
        }
        w = w + (i + 1) * v;
        prev = v;
        i = i + 1;
    }
    return w;
}

function fillRandom(ArrayList<Int> xs, int n, int seed): int {
    xs.clear();
    int s = seed;
    for (int i = 0; i < n; i = i + 1) {
        s = (s * 48271) % 2147483647;
        xs.add(new Int(s % 1000000));
    }
    return s;
}

function sortRandom(ArrayList<Int> xs, Comparator<Int> cmp, int n, int rounds): int {
    int seed = 12345;
    int acc = 0;
    for (int r = 0; r < rounds; r = r + 1) {
        seed = fillRandom(xs, n, seed);
        xs.sortWith(cmp);
        int c = sortedChecksum(xs);
        if (c < 0) {
            return -1;
        }
        acc = acc + c;
    }
    return acc;
}

function sortAlreadySorted(ArrayList<Int> xs, Comparator<Int> cmp, int n, int rounds): int {
    xs.clear();
    for (int i = 0; i < n; i = i + 1) {
        xs.add(new Int(i * 7));
    }
    int acc = 0;
    for (int r = 0; r < rounds; r = r + 1) {
        xs.sortWith(cmp);
        int c = sortedChecksum(xs);
        if (c < 0) {
            return -1;
        }
        acc = acc + c;
    }
    return acc;
}

function sortReversed(ArrayList<Int> xs, Comparator<Int> cmp, int n, int rounds): int {
    int acc = 0;
    for (int r = 0; r < rounds; r = r + 1) {
        xs.clear();
        for (int i = n - 1; i >= 0; i = i - 1) {
            xs.add(new Int(i * 7 + 3));
        }
        xs.sortWith(cmp);
        int c = sortedChecksum(xs);
        if (c < 0) {
            return -1;
        }
        acc = acc + c;
    }
    return acc;
}

Comparator<Int> byValue = (a, b) -> a.getValue() - b.getValue();
ArrayList<Int> work = new ArrayList<Int>();

int RAND_N = 2000;
int RAND_ROUNDS = 10;
int DEEP_N = 300;
int DEEP_ROUNDS = 4;

// Random runs first so the comparator and sort are warm for the deep phases.
int randomSum = sortRandom(work, byValue, RAND_N, RAND_ROUNDS);
int sortedSum = sortAlreadySorted(work, byValue, DEEP_N, DEEP_ROUNDS);
int reversedSum = sortReversed(work, byValue, DEEP_N, DEEP_ROUNDS);

print("list_sort_hot random=" + randomSum + " sorted=" + sortedSum + " reversed=" + reversedSum);
