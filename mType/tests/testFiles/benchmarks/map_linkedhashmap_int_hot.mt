// MYT-585 AC9: Int-keyed map workload on LinkedHashMap, through a Map<Int, Int>
// receiver. One of two benchmarks with the same workload (map_hashmap_int_hot,
// map_linkedhashmap_int_hot) so the native-store HashMap and the pure-.mt
// LinkedHashMap compare directly; the factor is recorded in
// docs/bench-baseline.md and website/docs/stdlib/collections.md.
// TARGET: ~0.5-2s JIT-on.
// Path: put / get / remove / getKeys on 2000 keys, 200 rounds.

import * from "../lib/collections/LinkedHashMap.mt";
import * from "../lib/interfaces/Map.mt";
import * from "../lib/primitives/Int.mt";

function round(Map<Int, Int> m, int r): int {
    int sum = 0;
    for (int i = 0; i < 2000; i = i + 1) {
        m.put(i, i + r);
    }
    for (int i = 0; i < 2000; i = i + 1) {
        sum = sum + m.get(i).getValue();
    }
    for (int i = 0; i < 2000; i = i + 2) {
        m.remove(i);
    }
    Int[] keys = m.getKeys();
    sum = sum + keys.length + m.size();
    m.clear();
    return sum;
}

int total = 0;
for (int r = 0; r < 200; r = r + 1) {
    total = total + round(new LinkedHashMap<Int, Int>(), r);
}
print("map_linkedhashmap_int_hot total=" + total);
