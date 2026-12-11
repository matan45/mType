// MYT-577: min / max return T? - the element, or null on an empty stream - and
// are narrowed with a null check before use.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/primitives/Int.mt";

function show(Int? v): string {
    if (v == null) { return "null"; }
    return "" + v.getValue();
}

Int[] data = [new Int(4), new Int(-1), new Int(9), new Int(2)];
print("min " + show(Streams::of<Int>(data).min(Comparators::naturalOrder<Int>())));
print("max " + show(Streams::of<Int>(data).max(Comparators::naturalOrder<Int>())));
print("one " + show(Streams::of<Int>([new Int(3)]).max((a, b) -> a.getValue() - b.getValue())));
print("empty min " + show(Streams::empty<Int>().min(Comparators::naturalOrder<Int>())));
print("empty max " + show(Streams::empty<Int>().max(Comparators::naturalOrder<Int>())));

// Expected output:
// min -1
// max 9
// one 3
// empty min null
// empty max null
