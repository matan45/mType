// MYT-587 hot variant: 4000 rounds of put / get / floorKey / remove on a
// TreeMap<Int, Int> through a SortedMap receiver, so rebalancing, the
// comparator lambda and the navigation loops are compiled.
import * from "../../lib/collections/TreeMap.mt";
import * from "../../lib/interfaces/SortedMap.mt";
import * from "../../lib/primitives/Int.mt";

SortedMap<Int, Int> m = TreeMap::natural<Int, Int>();
int state = 11;
int checksum = 0;
for (int i = 0; i < 4000; i = i + 1) {
    state = (state * 75 + 74) % 65537;
    int k = state % 1500;
    m.put(k, i);
    Int? f = m.floorKey((k * 7) % 1500);
    if (f != null) { checksum = checksum + f.getValue(); }
    if (i % 3 == 0) { m.remove((k * 13) % 1500); }
}
print("size " + m.size() + " first " + m.firstKey() + " last " + m.lastKey() + " checksum " + checksum);

// Expected output:
// size 1104 first 0 last 1499 checksum 2967444
