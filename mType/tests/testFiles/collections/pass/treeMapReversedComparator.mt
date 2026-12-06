// MYT-587: a reversed comparator sorts descending; first/last and the
// navigation methods follow the comparator's order (floor is the nearest key
// on the "smaller" side of the comparator, i.e. numerically larger).
import * from "../../lib/collections/TreeMap.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

TreeMap<Int, String> desc = new TreeMap<Int, String>(Comparators::reverseOrder<Int>());
int[] keys = [3, 9, 1, 7, 5];
for (int k : keys) { desc.put(k, "v" + k); }
print(desc.toString());
print("firstKey " + desc.firstKey() + " lastKey " + desc.lastKey() + " floor(6) " + desc.floorKey(6) + " ceiling(6) " + desc.ceilingKey(6));

TreeMap<String, Int> byLength = new TreeMap<String, Int>((a, b) -> a.length() - b.length());
byLength.put("kiwi", 1);
byLength.put("fig", 2);
byLength.put("banana", 3);
byLength.put("pear", 4);
print("by length (pear replaces kiwi's entry): " + byLength.toString());

// Expected output:
// {9=v9, 7=v7, 5=v5, 3=v3, 1=v1}
// firstKey 9 lastKey 1 floor(6) 7 ceiling(6) 5
// by length (pear replaces kiwi's entry): {fig=2, kiwi=4, banana=3}
