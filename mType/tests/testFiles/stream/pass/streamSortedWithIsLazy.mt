// MYT-572: sortedWith is lazy. It used to drain its upstream when called, so a
// peek before it fired with no terminal operation. Now the upstream is drained
// and sorted on the first pull.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

int peeks = 0;
Int[] data = [new Int(3), new Int(1), new Int(2)];
Stream<Int> sorted = Streams::of<Int>(data)
    .peek(x -> { peeks = peeks + 1; })
    .sortedWith((a, b) -> a.getValue() - b.getValue());
print("after sortedWith, peeks: " + peeks);

string out = "";
sorted.forEach(x -> { out = out + x.getValue() + " "; });
print("sorted: " + out);
print("after forEach, peeks: " + peeks);

// Expected output:
// after sortedWith, peeks: 0
// sorted: 1 2 3
// after forEach, peeks: 3
