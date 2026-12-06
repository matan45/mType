// MYT-583: the breaking release removed sortedWith(cmp); sorted(cmp) is the
// one name. What a script author sees when calling the removed name through a
// Stream<T> receiver.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
xs.add(2);
xs.add(1);
Stream<Int> s = xs.stream();
Int[] out = s.sortedWith((a, b) -> a.getValue() - b.getValue()).toArray();
print(out.length);

// Expected error: Method 'sortedWith' not found in interface 'Stream' or its parent interfaces
