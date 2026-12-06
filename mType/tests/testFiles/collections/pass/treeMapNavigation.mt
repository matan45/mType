// MYT-587: firstKey/lastKey and the four navigation methods, including the
// null answers past either end and exact matches, through a SortedMap<K, V>
// receiver.
import * from "../../lib/collections/TreeMap.mt";
import * from "../../lib/interfaces/SortedMap.mt";
import * from "../../lib/primitives/Int.mt";

function show(Int? k): string {
    if (k == null) { return "null"; }
    return "" + k;
}

SortedMap<Int, Int> m = TreeMap::natural<Int, Int>();
int[] keys = [10, 20, 30, 40, 50];
for (int k : keys) { m.put(k, k * 100); }
print("first " + m.firstKey() + " last " + m.lastKey());
print("floor: 25->" + show(m.floorKey(25)) + " 30->" + show(m.floorKey(30)) + " 5->" + show(m.floorKey(5)));
print("ceiling: 25->" + show(m.ceilingKey(25)) + " 30->" + show(m.ceilingKey(30)) + " 55->" + show(m.ceilingKey(55)));
print("lower: 30->" + show(m.lowerKey(30)) + " 10->" + show(m.lowerKey(10)) + " 99->" + show(m.lowerKey(99)));
print("higher: 30->" + show(m.higherKey(30)) + " 50->" + show(m.higherKey(50)) + " 0->" + show(m.higherKey(0)));

// Expected output:
// first 10 last 50
// floor: 25->20 30->30 5->null
// ceiling: 25->30 30->30 55->null
// lower: 30->20 10->null 99->50
// higher: 30->40 50->null 0->10
