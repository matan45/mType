// Error (MYT-577): min() returns T?. Calling a method on the result without a
// null check is a compile error (MT-E2007), here through a Stream<Int> variable
// (an interface receiver, MYT-596) on a non-empty stream.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
xs.add(new Int(3));
xs.add(new Int(1));
Stream<Int> s = xs.stream();
print(s.min((a, b) -> a.getValue() - b.getValue()).getValue());
