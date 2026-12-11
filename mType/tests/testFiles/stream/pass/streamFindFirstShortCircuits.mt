// MYT-577: findFirst() pulls one element and stops: a peek before it runs once,
// even on a range of 1000 elements, and the source is closed.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

int pulled = 0;
Int? first = Streams::range(0, 1000).peek(x -> { pulled = pulled + 1; }).findFirst();
print("pulled " + pulled);
if (first != null) {
    print("first " + first.getValue());
}
int tested = 0;
Int? firstOdd = Streams::range(0, 1000).filter(x -> { tested = tested + 1; return x.getValue() % 2 == 1; }).findFirst();
print("predicate calls " + tested);

// Expected output:
// pulled 1
// first 0
// predicate calls 2
