// MYT-588: Lists::of builds an unmodifiable list in one expression; the
// array literal boxes its elements in this typed position (AC7). Lists::copyOf
// copies any Iterable, Lists::empty is empty; reads work, writes throw.
import * from "../../lib/utils/Lists.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/exceptions/UnsupportedOperationException.mt";

List<Int> xs = Lists::of<Int>([3, 1, 2]);
print("of: " + xs.toString() + " size " + xs.size() + " get(1) " + xs.get(1) + " boxed " + (xs.get(0).getValue() + 10));
List<String> words = Lists::of<String>(["b", "a"]);
print("strings: " + words.toString() + " indexOf a " + words.indexOf("a") + " contains b " + words.contains("b"));
HashSet<Int> source = new HashSet<Int>();
source.add(7);
List<Int> copy = Lists::copyOf<Int>(source);
source.add(8);
print("copyOf is a copy: " + copy.toString());
List<Int> none = Lists::empty<Int>();
print("empty: " + none.isEmpty() + " " + none.toString() + " firstOrNull null " + (none.firstOrNull() == null));
try {
    xs.add(0, 9);
} catch (UnsupportedOperationException e) {
    print(e.getMessage());
}
print("equals ArrayList-like content: " + xs.equals(Lists::of<Int>([3, 1, 2])));

// Expected output:
// of: [3, 1, 2] size 3 get(1) 1 boxed 13
// strings: [b, a] indexOf a 1 contains b true
// copyOf is a copy: [7]
// empty: true [] firstOrNull null true
// UnmodifiableList.add: the list is read-only
// equals ArrayList-like content: true
