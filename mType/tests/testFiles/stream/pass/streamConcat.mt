// MYT-579: Streams::concat yields the first stream's elements, then the
// second's, lazily; both parents are consumed.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

Int[] a = [new Int(1), new Int(2)];
Int[] b = [new Int(3)];
Stream<Int> first = Streams::of<Int>(a);
Stream<Int> second = Streams::of<Int>(b);
int pulls = 0;
Stream<Int> both = Streams::concat<Int>(first.peek(x -> { pulls = pulls + 1; }), second);
print("before terminal " + pulls);
print("joined " + both.joinToString(" ") + ", pulls " + pulls);
try {
    second.count();
} catch (IllegalStateException e) {
    print("parent consumed: " + e.getMessage());
}
print("empty sides: " + Streams::concat<Int>(Streams::empty<Int>(), Streams::of<Int>(b)).joinToString(" "));

// Expected output:
// before terminal 0
// joined 1 2 3, pulls 2
// parent consumed: Stream has already been operated upon or closed
// empty sides: 3
