// MYT-579: Streams::iterate is infinite and lazy; limit ends it.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

print(Streams::iterate<Int>(new Int(1), x -> new Int(x.getValue() * 2)).limit(10).joinToString(" "));
int calls = 0;
Streams::iterate<Int>(new Int(0), x -> { calls = calls + 1; return new Int(x.getValue() + 1); }).limit(3).count();
print("step calls for 3 elements: " + calls);

// Expected output:
// 1 2 4 8 16 32 64 128 256 512
// step calls for 3 elements: 2
