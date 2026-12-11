// MYT-579 hot variant: the new intermediates and sources 2000 times over
// sequences of at most 8 elements (under the MYT-254 depth-2 OSR threshold).
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

Int[] data = [new Int(1), new Int(4), new Int(2), new Int(4), new Int(7), new Int(1), new Int(9), new Int(3)];
int total = 0;
for (int round = 0; round < 2000; round++) {
    total = total + Streams::of<Int>(data).takeWhile(x -> x.getValue() < 7).count();
    total = total + Streams::of<Int>(data).dropWhile(x -> x.getValue() < 7).count();
    total = total + Streams::of<Int>(data).distinct().count();
    total = total + Streams::of<Int>(data).sortedBy<Int>(x -> x).limit(1).sumInt(x -> x.getValue());
    total = total + Streams::of<Int>(data).chunk(3).count();
    total = total + Streams::iterate<Int>(new Int(1), x -> new Int(x.getValue() + 1)).limit(8).sumInt(x -> x.getValue());
}
print("total " + total);

// Expected output:
// total 108000
