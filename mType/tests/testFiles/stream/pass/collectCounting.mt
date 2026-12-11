// MYT-578: Collectors::counting returns the number of elements as an Int.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/primitives/Int.mt";

Int many = Streams::range(0, 10).filter(x -> x.getValue() % 3 == 0).collect(Collectors::counting<Int>());
Int one = Streams::range(5, 6).collect(Collectors::counting<Int>());
Int none = Streams::empty<Int>().collect(Collectors::counting<Int>());
print("counts " + many.getValue() + " " + one.getValue() + " " + none.getValue());

// Expected output:
// counts 4 1 0
