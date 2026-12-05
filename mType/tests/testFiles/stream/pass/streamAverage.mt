// MYT-577: average(ToFloatFunction) returns the arithmetic mean as a float; an
// empty stream throws NoSuchElementException (float? does not exist).
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/NoSuchElementException.mt";

Int[] nums = [new Int(1), new Int(2), new Int(3), new Int(4)];
print("average " + Streams::of<Int>(nums).average(x -> x.getValue() * 1.0));
print("one " + Streams::of<Int>([new Int(7)]).average(x -> x.getValue() * 1.0));
try {
    Streams::empty<Int>().average(x -> x.getValue() * 1.0);
} catch (NoSuchElementException e) {
    print("empty: " + e.getMessage());
}

// Expected output:
// average 2.5
// one 7
// empty: Stream.average: stream is empty
