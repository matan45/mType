// MYT-577 hot variant: the new terminals 2000 times over sequences of at most
// 8 elements (under the MYT-254 depth-2 OSR threshold), including the empty
// and one-element cases.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

function valueOr(Int? v, int fallback): int {
    if (v == null) { return fallback; }
    return v.getValue();
}

Int[] data = [new Int(5), new Int(3), new Int(8), new Int(1), new Int(9), new Int(2), new Int(7), new Int(4)];
Int[] one = [new Int(6)];
Int[] none = new Int[0];
int total = 0;
for (int round = 0; round < 2000; round++) {
    total = total + valueOr(Streams::of<Int>(data).findFirst(), 0);
    total = total + valueOr(Streams::of<Int>(data).min((a, b) -> a.getValue() - b.getValue()), 0);
    total = total + valueOr(Streams::of<Int>(data).max((a, b) -> a.getValue() - b.getValue()), 0);
    total = total + valueOr(Streams::of<Int>(data).reduce((a, b) -> new Int(a.getValue() + b.getValue())), 0);
    total = total + valueOr(Streams::of<Int>(one).minBy<Int>(x -> x), 0);
    total = total + valueOr(Streams::of<Int>(none).maxBy<Int>(x -> x), 100);
    total = total + Streams::of<Int>(data).fold<Int>(new Int(0), (acc, x) -> new Int(acc.getValue() + 1)).getValue();
    total = total + Streams::of<Int>(data).sumInt(x -> x.getValue());
    total = total + new String(Streams::of<Int>(one).joinToString(",")).length();
}
print("total " + total);

// Expected output:
// total 416000
