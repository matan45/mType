// MYT-614 (item 1): for-each over a List<T>-typed variable. TARGET: ~0.3-1s
// JIT-on.
// Path: the source is interface-typed, so the loop is lowered to
// GET_ITERATOR / ITERATOR_HAS_NEXT / ITERATOR_NEXT / ITERATOR_CLOSE (the
// ArrayList index fast path is keyed on a class-typed source).
// Companion of list_iface_iteration_hot.mt, which drives the same iterator
// through explicit interface calls (it was written while this loop did not
// compile), and of for_each_loop.mt, the class-typed for-each. Sizes mirror
// both (M = 1000, N = 2000) so the three compare directly.

import * from "../lib/collections/ArrayList.mt";
import * from "../lib/interfaces/List.mt";
import * from "../lib/primitives/Int.mt";

function sumViaIface(List<Int> xs): int {
    int s = 0;
    for (Int x : xs) {
        s = s + x.getValue();
    }
    return s;
}

int M = 1000;
List<Int> data = new ArrayList<Int>();
for (int i = 0; i < M; i = i + 1) {
    data.add(new Int(i));
}

int N = 2000;
int total = 0;
for (int j = 0; j < N; j = j + 1) {
    total = total + sumViaIface(data);
}

print("list_iface_foreach_hot total=" + total);
