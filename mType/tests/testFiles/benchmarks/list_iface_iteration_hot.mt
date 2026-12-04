// MYT-568: baseline for list iteration through a List<T>-typed variable before
// the MYT-573 base-class refactor (AbstractList). TARGET: ~0.3-1s JIT-on.
// Path: interface dispatch List<Int>.iterator() -> Iterator<Int>.hasNext()/
// next() on ListIterator, all through interface-typed receivers.
// `for (Int x : xs)` over a List<Int> does not compile yet (MYT-614 item 1,
// canary collections/pass/ifaceIterableForEach.mt), so this drives the
// iterator protocol explicitly. When item 1 is fixed, switch to for-each and
// capture a new baseline (for-each then lowers to GET_ITERATOR /
// ITERATOR_HAS_NEXT / ITERATOR_NEXT rather than interface calls).
// Sizes mirror for_each_loop.mt (M = 1000, N = 2000) so the two compare
// directly: same data, class-typed for-each there, interface iterator here.

import * from "../lib/collections/ArrayList.mt";
import * from "../lib/interfaces/List.mt";
import * from "../lib/Iterator.mt";
import * from "../lib/primitives/Int.mt";

function sumViaIface(List<Int> xs): int {
    int s = 0;
    Iterator<Int> it = xs.iterator();
    while (it.hasNext()) {
        Int x = it.next();
        s = s + x.getValue();
    }
    it.close();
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

print("list_iface_iteration_hot total=" + total);
