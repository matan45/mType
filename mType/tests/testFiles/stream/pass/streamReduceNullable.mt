// MYT-577: reduce(BinaryOperator<T>) returns T?: null on an empty stream, the
// element on a one-element stream (the operator never runs), the reduction
// otherwise.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

function show(Int? v): string {
    if (v == null) { return "null"; }
    return "" + v.getValue();
}

int calls = 0;
Int[] data = [new Int(1), new Int(2), new Int(3), new Int(4)];
print("many " + show(Streams::of<Int>(data).reduce((a, b) -> new Int(a.getValue() * b.getValue()))));
print("one " + show(Streams::of<Int>([new Int(6)]).reduce((a, b) -> { calls = calls + 1; return a; })) + ", operator calls " + calls);
print("empty " + show(Streams::empty<Int>().reduce((a, b) -> a)));

// Expected output:
// many 24
// one 6, operator calls 0
// empty null
