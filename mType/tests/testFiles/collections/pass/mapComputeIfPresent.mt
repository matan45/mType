// MYT-575: computeIfPresent remaps a present key, removes it when the function
// returns null, and does nothing (returns null) for an absent key.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

function show(Int? v): string {
    if (v == null) { return "null"; }
    return "" + v.getValue();
}

Map<String, Int> stock = new HashMap<String, Int>();
stock.put(new String("apple"), new Int(3));
stock.put(new String("pear"), new Int(1));
print("decrement apple: " + show(stock.computeIfPresent(new String("apple"), (k, v) -> new Int(v.getValue() - 1))));
print("absent: " + show(stock.computeIfPresent(new String("kiwi"), (k, v) -> new Int(100))));
print("pear to zero removes: " + show(stock.computeIfPresent(new String("pear"), (k, v) -> {
    if (v.getValue() <= 1) { return null; }
    return new Int(v.getValue() - 1);
})));
print("now: " + stock.toString() + ", has pear " + stock.containsKey(new String("pear")));

// Expected output:
// decrement apple: 2
// absent: null
// pear to zero removes: null
// now: {apple=2}, has pear false
