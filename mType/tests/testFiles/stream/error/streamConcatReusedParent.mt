// Error (MYT-579): concat consumes both parents; using one afterwards throws
// IllegalStateException.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

Stream<Int> a = Streams::range(0, 2);
Stream<Int> b = Streams::range(2, 4);
Stream<Int> both = Streams::concat<Int>(a, b);
a.count();
print("should not reach");
