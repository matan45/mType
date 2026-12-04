// MYT-568: one-off probe, NOT a canonical benchmark and NOT registered in
// IntegrationTestSuite (like lexer_stress.mt). It measures what happens when
// ArrayList.sortWith sorts an already-sorted list larger than the VM
// call-depth limit.
// SortUtils::quicksort (lib/utils/SortUtils.mt:24-49) is a recursive
// last-pivot Lomuto quicksort: on sorted input every partition peels off one
// element, so recursion reaches n + ~5 frames. With the VM limit at 10000
// frames (constants/ExecutionMode.hpp), N = 11000 is predicted to fail with
// "Stack overflow: Maximum call stack depth of 10000 exceeded." after roughly
// 60M compares (tens of seconds JIT-on, longer with --no-jit).
// Run each tier directly and record exit code, error text and wall time in
// docs/bench-baseline.md:
//   bin\mType\Release\x64\mType.exe mType\tests\testFiles\benchmarks\list_sort_sorted_probe.mt
//   bin\mType\Release\x64\mType.exe --no-jit mType\tests\testFiles\benchmarks\list_sort_sorted_probe.mt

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

function sortSorted(int n): int {
    Comparator<Int> byValue = (a, b) -> a.getValue() - b.getValue();
    ArrayList<Int> xs = new ArrayList<Int>();
    for (int i = 0; i < n; i = i + 1) {
        xs.add(new Int(i));
    }
    xs.sortWith(byValue);
    return sortedChecksum(xs);
}

int N = 11000;
print("list_sort_sorted_probe n=" + N + " checksum=" + sortSorted(N));
