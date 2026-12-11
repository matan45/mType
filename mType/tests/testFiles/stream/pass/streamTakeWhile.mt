// MYT-579: takeWhile passes elements until the first one the predicate rejects,
// and stops pulling there (a peek counts the pulls).
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

Int[] data = [new Int(1), new Int(2), new Int(5), new Int(1), new Int(2)];
int pulled = 0;
string out = Streams::of<Int>(data).peek(x -> { pulled = pulled + 1; }).takeWhile(x -> x.getValue() < 3).joinToString(" ");
print("taken: " + out + ", pulled " + pulled);
print("none taken: [" + Streams::of<Int>(data).takeWhile(x -> x.getValue() > 10).joinToString(" ") + "]");
print("all taken: " + Streams::of<Int>(data).takeWhile(x -> true).count());

// Expected output:
// taken: 1 2, pulled 3
// none taken: []
// all taken: 5
