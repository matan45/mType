// MYT-577: findFirst() returns T?: the first element, or null on an empty stream.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

function show(Int? v): string {
    if (v == null) { return "null"; }
    return "" + v.getValue();
}

Int[] data = [new Int(7), new Int(8), new Int(9)];
print("many: " + show(Streams::of<Int>(data).findFirst()));
print("after filter: " + show(Streams::of<Int>(data).filter(x -> x.getValue() > 7).findFirst()));
print("one: " + show(Streams::of<Int>([new Int(5)]).findFirst()));
print("empty: " + show(Streams::empty<Int>().findFirst()));
print("filtered to empty: " + show(Streams::of<Int>(data).filter(x -> x.getValue() > 100).findFirst()));

// Expected output:
// many: 7
// after filter: 8
// one: 5
// empty: null
// filtered to empty: null
