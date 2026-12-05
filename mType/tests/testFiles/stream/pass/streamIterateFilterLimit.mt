// MYT-579: an infinite iterate followed by filter and limit terminates, because
// filter does not read ahead (MYT-572).
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

print(Streams::iterate<Int>(new Int(1), x -> new Int(x.getValue() + 1)).filter(x -> x.getValue() % 5 == 0).limit(4).joinToString(" "));
print(Streams::iterate<Int>(new Int(1), x -> new Int(x.getValue() + 1)).filter(x -> x.getValue() > 1000).findFirst() != null);

// Expected output:
// 5 10 15 20
// true
