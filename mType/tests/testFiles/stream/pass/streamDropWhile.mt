// MYT-579: dropWhile skips elements until the first one the predicate rejects,
// then passes that one and every later element (later matches are kept).
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

Int[] data = [new Int(1), new Int(2), new Int(5), new Int(1), new Int(2)];
print("dropped: " + Streams::of<Int>(data).dropWhile(x -> x.getValue() < 3).joinToString(" "));
print("none dropped: " + Streams::of<Int>(data).dropWhile(x -> x.getValue() > 10).joinToString(" "));
print("all dropped: [" + Streams::of<Int>(data).dropWhile(x -> true).joinToString(" ") + "]");

// Expected output:
// dropped: 5 1 2
// none dropped: 1 2 5 1 2
// all dropped: []
