// MYT-572: distinct does not read ahead. With distinct().limit(2) the source
// is pulled only up to the second new element; DistinctIterator.next() used to
// pull until the third one before returning the second.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

Int[] data = [new Int(1), new Int(1), new Int(2), new Int(2), new Int(3), new Int(3), new Int(4)];
int pulled = 0;
string out = "";
Streams::of<Int>(data)
    .peek(x -> { pulled = pulled + 1; })
    .distinct()
    .limit(2)
    .forEach(x -> { out = out + x.getValue() + " "; });
print("distinct: " + out);
print("pulled: " + pulled);

// Expected output:
// distinct: 1 2
// pulled: 3
