// MYT-587 AC3: 10000 keys inserted in ascending order (the input that turns
// an unbalanced tree into a list) complete without a stack overflow, and the
// tree height stays within twice the base-2 logarithm of the size; the same
// for descending order and after removing every other key.
import * from "../../lib/collections/TreeMap.mt";
import * from "../../lib/primitives/Int.mt";

function log2(int n): int {
    int k = 0;
    int p = 1;
    while (p * 2 <= n) { p = p * 2; k = k + 1; }
    return k;
}

function report(string name, TreeMap<Int, Int> m): void {
    int bound = 2 * log2(m.size());
    print(name + ": size " + m.size() + " height " + m.height() + " within 2*log2: " + (m.height() <= bound) + " first " + m.firstKey() + " last " + m.lastKey());
}

TreeMap<Int, Int> up = TreeMap::natural<Int, Int>();
for (int i = 0; i < 10000; i = i + 1) { up.put(i, i); }
report("ascending", up);

TreeMap<Int, Int> down = TreeMap::natural<Int, Int>();
for (int i = 10000; i > 0; i = i - 1) { down.put(i, i); }
report("descending", down);

for (int i = 0; i < 10000; i = i + 2) { up.remove(i); }
report("after removing evens", up);

// Expected output:
// ascending: size 10000 height 14 within 2*log2: true first 0 last 9999
// descending: size 10000 height 14 within 2*log2: true first 1 last 10000
// after removing evens: size 5000 height 13 within 2*log2: true first 1 last 9999
